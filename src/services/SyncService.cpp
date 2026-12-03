#include "services/SyncService.h"

#include <QCryptographicHash>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <QThread>
#include <QUrl>
#include <memory>

#include "core/Sync.h"
#include "services/Controller.h"
#include "services/LogJson.h"

namespace ironlog {

namespace {

SyncService* g_instance = nullptr;

qint64 nowMs() { return QDateTime::currentMSecsSinceEpoch(); }

bool isEmpty(const Log& log) {
    return log.sessions.empty() && log.sets.empty() && log.cardio.empty() && log.mobility.empty()
           && log.checkIns.empty() && log.photos.empty() && log.reviews.empty() && log.gameModes.empty()
           && log.pauses.empty() && log.tokenUses.empty() && log.rewards.empty() && log.limitations.empty()
           && log.pain.empty() && log.goalTests.empty() && log.triggers.empty();
}

QString str(const QJsonObject& o, const char* key) { return o.value(QLatin1String(key)).toString(); }

} // namespace

SyncService::SyncService(Controller* controller, QString accountFile, QObject* parent)
    : QObject(parent), m_c(controller), m_file(std::move(accountFile)) {
    g_instance = this;
    load();
    m_state = signedIn() ? State::Idle : State::SignedOut;

    m_debounce.setSingleShot(true);
    m_debounce.setInterval(kDebounceMs);
    m_retry.setSingleShot(true);
    m_retry.setInterval(kRetryMs);
    m_periodic.setInterval(kPeriodicMs);
    connect(&m_debounce, &QTimer::timeout, this, &SyncService::sync);
    connect(&m_retry, &QTimer::timeout, this, &SyncService::sync);
    connect(&m_periodic, &QTimer::timeout, this, [this] {
        if (m_state == State::Idle) sync();
    });

    // Every LOCAL edit (not a sync result) marks the log dirty and schedules
    // a sync a few seconds later, so a burst of sets uploads once.
    connect(m_c, &Controller::edited, this, [this] {
        m_dirty = true;
        ++m_edits;
        save();
        if (m_auto && signedIn()) m_debounce.start();
    });

    // A phone app is "closed" by switching away, not by quitting: that is the
    // moment to upload. Coming back is the moment to fetch.
    if (auto* gui = qobject_cast<QGuiApplication*>(QCoreApplication::instance())) {
        connect(gui, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState s) {
            if (!m_auto || !signedIn()) return;
            if (s == Qt::ApplicationActive) {
                if (nowMs() - m_lastSyncMs > 30 * 1000) sync();
            } else if (m_dirty) {
                sync();   // Inactive / Hidden / Suspended: send what's waiting now
            }
        });
    }

    if (signedIn()) {
        m_periodic.start();
        QTimer::singleShot(1500, this, [this] {
            if (m_auto) sync();
        });
    }
}

SyncService::~SyncService() {
    if (g_instance == this) g_instance = nullptr;
}

SyncService* SyncService::instance() { return g_instance; }

void SyncService::setAutoSync(bool on) {
    m_auto = on;
    if (!on) {
        m_debounce.stop();
        m_retry.stop();
        m_periodic.stop();
    } else if (signedIn()) {
        m_periodic.start();
    }
}

void SyncService::setState(State s, const QString& problem) {
    m_state = s;
    m_problem = problem;
    emit changed();
}

// ---- persistence (ironlog.account.json) -------------------------------------------

void SyncService::load() {
    QFile f(m_file);
    if (!f.open(QIODevice::ReadOnly)) return;
    const QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
    m_server = str(o, "server");
    m_user = str(o, "user");
    m_boundUser = str(o, "boundUser");
    m_deviceToken = str(o, "deviceToken");
    m_revisions = o.value(QStringLiteral("revisions")).toObject();
    m_lastSyncMs = o.value(QStringLiteral("lastSyncMs")).toInteger();
    m_dirty = o.value(QStringLiteral("dirty")).toBool();
    m_client.setServer(m_server);
}

void SyncService::save() const {
    const QJsonObject o{
        {QStringLiteral("server"), m_server},
        {QStringLiteral("user"), m_user},
        {QStringLiteral("boundUser"), m_boundUser},
        {QStringLiteral("deviceToken"), m_deviceToken},
        {QStringLiteral("revisions"), m_revisions},
        {QStringLiteral("lastSyncMs"), m_lastSyncMs},
        {QStringLiteral("dirty"), m_dirty},
    };
    QSaveFile f(m_file);
    if (f.open(QIODevice::WriteOnly)) {
        f.write(QJsonDocument(o).toJson(QJsonDocument::Indented));
        f.commit();
    }
}

qint64 SyncService::lastRevision() const { return m_revisions.value(syncKey()).toInteger(0); }

// ---- account: sign in, join, sign out ----------------------------------------------

void SyncService::endAccount(const QString& code, int retryAfter) {
    m_busy = false;
    emit changed();
    emit accountDone(code, retryAfter);
}

bool SyncService::readyFor(const QString& server, const QString& user) {
    if (server.isEmpty()) {
        endAccount(QStringLiteral("bad_server"));
        return false;
    }
    if (!m_boundUser.isEmpty() && m_boundUser != user) {
        endAccount(QStringLiteral("other_owner"));
        return false;
    }
    m_busy = true;
    emit changed();
    m_session.clear();
    m_client.setToken({});
    m_client.setServer(server);
    return true;
}

void SyncService::derive(const QString& password, const login::Kdf& kdf, std::function<void(QString)> next) {
    // PBKDF2 takes about a second (a few on a phone): on the GUI thread the
    // whole app would freeze, spinner included. So: a worker thread, and the
    // result comes back through a queued signal to THIS thread.
    auto result = std::make_shared<QString>();
    QThread* worker = QThread::create([password, kdf, result] { *result = login::loginKey(password, kdf); });
    connect(worker, &QThread::finished, this, [worker, result, next = std::move(next)] {
        worker->deleteLater();
        next(*result);
    });
    worker->start();
}

void SyncService::signIn(const QString& server, const QString& user, const QString& password) {
    if (m_busy) return;
    const QString url = login::normalizeServer(server);
    const QString name = user.trimmed().toLower();
    if (!readyFor(url, name)) return;

    m_client.get(QStringLiteral("/prelogin?user=") + QString::fromLatin1(QUrl::toPercentEncoding(name)),
                 [this, name, password](const SyncClient::Reply& r) {
        if (r.status != 200) return endAccount(r.status == 0 ? QStringLiteral("network") : QStringLiteral("server"));
        login::Kdf kdf;
        kdf.salt = str(r.body, "salt");
        kdf.name = str(r.body, "kdf");
        kdf.iterations = r.body.value(QStringLiteral("iterations")).toInt();
        derive(password, kdf, [this, name](const QString& key) {
            if (key.isEmpty()) return endAccount(QStringLiteral("server"));   // a KDF this app doesn't know
            m_client.post(QStringLiteral("/login"),
                          {{QStringLiteral("username"), name},
                           {QStringLiteral("loginKey"), key},
                           {QStringLiteral("device"), login::deviceLabel()}},
                          [this](const SyncClient::Reply& r) { afterAuth(r); });
        });
    });
    m_server = url;   // remembered for the form even if the sign-in fails
    m_user = name;
}

void SyncService::join(const QString& server, const QString& invite, const QString& user, const QString& password) {
    if (m_busy) return;
    const QString url = login::normalizeServer(server);
    const QString name = user.trimmed().toLower();
    if (!login::validUsername(name)) return endAccount(QStringLiteral("bad_username"));
    if (login::check(password, name, m_leaked) != login::Problem::None) return endAccount(QStringLiteral("weak"));
    if (!readyFor(url, name)) return;
    m_server = url;
    m_user = name;

    login::Kdf kdf;
    kdf.salt = login::newSalt();
    kdf.iterations = m_newIterations;
    derive(password, kdf, [this, name, invite, kdf](const QString& key) {
        m_client.post(QStringLiteral("/register"),
                      {{QStringLiteral("invite"), invite.trimmed()},
                       {QStringLiteral("username"), name},
                       {QStringLiteral("salt"), kdf.salt},
                       {QStringLiteral("kdf"), kdf.name},
                       {QStringLiteral("iterations"), kdf.iterations},
                       {QStringLiteral("loginKey"), key},
                       {QStringLiteral("device"), login::deviceLabel()}},
                      [this](const SyncClient::Reply& r) { afterAuth(r); });
    });
}

void SyncService::afterAuth(const SyncClient::Reply& r) {
    const QString token = str(r.body, "deviceToken");
    if (r.status != 200 || token.isEmpty()) {
        const QString e = r.error();
        if (r.status == 0) return endAccount(QStringLiteral("network"));
        if (r.status == 401) return endAccount(QStringLiteral("wrong"));
        if (r.status == 429) return endAccount(QStringLiteral("brake"), r.body.value(QStringLiteral("retryAfter")).toInt(60));
        if (r.status == 403) return endAccount(QStringLiteral("bad_invite"));
        if (r.status == 409) return endAccount(QStringLiteral("taken"));
        if (e == QLatin1String("bad_username")) return endAccount(QStringLiteral("bad_username"));
        return endAccount(QStringLiteral("server"));
    }
    m_user = str(r.body, "username");
    m_deviceToken = token;
    m_session = str(r.body, "token");
    m_client.setToken(m_session);

    // The first account on this device owns its log from now on. Sample data
    // was only for looking around: it never goes to a server.
    if (m_boundUser.isEmpty()) {
        m_boundUser = m_user;
        if (sync::hasDemo(m_c->log())) m_c->applySynced(sync::withoutDemo(m_c->log()));
    }
    save();
    setState(State::Idle);
    if (m_auto) m_periodic.start();
    endAccount(QString());
    sync();   // uploads what was logged before, fetches what the account has
}

void SyncService::signOut() {
    if (!signedIn()) return;
    // Tell the server, so the device leaves the list. Best effort: offline,
    // the device still signs out here; its token just lingers on the server.
    m_client.post(QStringLiteral("/logout"), {{QStringLiteral("deviceToken"), m_deviceToken}},
                  [](const SyncClient::Reply&) {});
    m_deviceToken.clear();
    m_session.clear();
    m_client.setToken({});
    m_devices.clear();
    m_syncing = false;
    m_debounce.stop();
    m_retry.stop();
    m_periodic.stop();
    save();   // keeps boundUser: this log still belongs to that account
    setState(State::SignedOut);
    emit devicesChanged();
}

void SyncService::signedOutRemotely() {
    m_deviceToken.clear();
    m_session.clear();
    m_client.setToken({});
    m_devices.clear();
    m_syncing = false;
    m_periodic.stop();
    save();
    setState(State::SignedOut,
             QStringLiteral("This device was signed out from another device. Your log stays here."));
    emit synced(false, m_problem);
    emit devicesChanged();
}

// ---- devices -----------------------------------------------------------------------

void SyncService::refreshDevices() {
    if (!signedIn()) return;
    withSession([this] {
        m_client.get(QStringLiteral("/devices"), [this](const SyncClient::Reply& r) {
            if (r.status == 401) { m_session.clear(); return; }
            if (r.status != 200) return;
            const QString mine = QString::fromLatin1(
                QCryptographicHash::hash(m_deviceToken.toLatin1(), QCryptographicHash::Sha256).toHex().left(12));
            m_devices.clear();
            for (const QJsonValue v : r.body.value(QStringLiteral("devices")).toArray()) {
                const QJsonObject o = v.toObject();
                DeviceInfo d;
                d.id = str(o, "id");
                d.label = str(o, "label");
                d.lastSeen = QDateTime::fromString(str(o, "lastSeen"), Qt::ISODate);
                d.thisDevice = d.id == mine;
                m_devices << d;
            }
            // This device first, then the most recently seen.
            std::stable_sort(m_devices.begin(), m_devices.end(), [](const DeviceInfo& a, const DeviceInfo& b) {
                if (a.thisDevice != b.thisDevice) return a.thisDevice;
                return a.lastSeen > b.lastSeen;
            });
            emit devicesChanged();
        });
    });
}

void SyncService::revokeDevice(const QString& id) {
    if (!signedIn()) return;
    withSession([this, id] {
        m_client.post(QStringLiteral("/devices/revoke"), {{QStringLiteral("id"), id}},
                      [this](const SyncClient::Reply&) { refreshDevices(); });
    });
}

// ---- one sync ----------------------------------------------------------------------

void SyncService::syncNow() {
    if (signedIn()) sync();
}

void SyncService::sync() {
    if (!signedIn()) return;
    if (m_syncing) {           // asked again mid-sync: run once more afterwards
        m_again = true;
        return;
    }
    m_syncing = true;
    m_attempts = 0;
    m_retriedAuth = false;
    m_debounce.stop();
    m_retry.stop();
    setState(State::Syncing);
    withSession([this] { pull(); });
}

void SyncService::withSession(std::function<void()> next) {
    if (!m_session.isEmpty()) return next();
    m_client.setToken({});
    m_client.post(QStringLiteral("/session"), {{QStringLiteral("deviceToken"), m_deviceToken}},
                  [this, next = std::move(next)](const SyncClient::Reply& r) {
        if (r.status == 200) {
            m_session = str(r.body, "token");
            m_client.setToken(m_session);
            return next();
        }
        if (r.status == 401) return signedOutRemotely();   // another device signed this one out
        fail(r, QStringLiteral("session"));
    });
}

void SyncService::pull() {
    // ?have=N lets the server answer "unchanged" without sending the log —
    // but only when nothing is waiting here and we really hold revision N.
    // Never for a server we haven't synced with yet (revision 0): that's
    // exactly the "new empty server" case, which must upload (§2f).
    const qint64 last = lastRevision();
    const bool canSkip = !m_dirty && last > 0 && !isEmpty(m_c->log());
    const QString path = canSkip ? QStringLiteral("/log?have=%1").arg(last) : QStringLiteral("/log");

    m_client.get(path, [this](const SyncClient::Reply& r) {
        if (r.status == 401 && !m_retriedAuth) {   // the server restarted: sessions are in memory
            m_retriedAuth = true;
            m_session.clear();
            return withSession([this] { pull(); });
        }
        if (r.status != 200) return fail(r, QStringLiteral("pull"));

        const qint64 revision = r.body.value(QStringLiteral("revision")).toInteger();
        if (r.body.value(QStringLiteral("unchanged")).toBool()) return finish(revision, 0);

        Log remote;
        const QString data = str(r.body, "data");
        if (!data.isEmpty()) {
            const ParseResult parsed = logFromJson(data.toUtf8(), m_c->catalog());
            // A copy this app can't fully read (a newer app wrote it) is never
            // merged and NEVER overwritten: dropping what we don't understand
            // would delete it for every device.
            if (parsed.status != ParseResult::Status::Ok || parsed.skippedItems > 0) {
                m_syncing = false;
                setState(State::Error, QStringLiteral("The server's copy comes from a newer IronLog. "
                                                      "Update this app; nothing was changed."));
                emit synced(false, m_problem);
                return;
            }
            remote = parsed.log;
        }

        const sync::MergeResult merged = sync::merge(m_c->log(), remote, m_lastSyncMs > 0 ? m_lastSyncMs : -1);
        if (merged.fromRemote > 0) m_c->applySynced(merged.log);   // shown now, not an edit
        if (merged.fromLocal > 0 || m_dirty) return push(revision, merged.log, merged.fromRemote);
        finish(revision, merged.fromRemote);
    });
}

void SyncService::push(qint64 baseRevision, const Log& log, int arrived) {
    const int editsAtPush = m_edits;
    const QJsonObject body{{QStringLiteral("baseRevision"), baseRevision},
                           {QStringLiteral("data"), QString::fromUtf8(logToJson(log))}};
    m_client.put(QStringLiteral("/log"), body, [this, editsAtPush, arrived](const SyncClient::Reply& r) {
        if (r.status == 200) {
            // An edit made while the PUT was on its way isn't in what we sent.
            if (m_edits == editsAtPush) m_dirty = false;
            return finish(r.body.value(QStringLiteral("revision")).toInteger(), arrived);
        }
        if (r.status == 409 && ++m_attempts < kMaxAttempts) return pull();   // someone wrote in between
        if (r.status == 401 && !m_retriedAuth) {
            m_retriedAuth = true;
            m_session.clear();
            return withSession([this] { pull(); });
        }
        fail(r, QStringLiteral("push"));
    });
}

void SyncService::finish(qint64 revision, int arrived) {
    m_revisions.insert(syncKey(), revision);
    m_lastSyncMs = nowMs();
    m_lastNote = arrived == 0 ? QStringLiteral("Nothing new")
               : arrived == 1 ? QStringLiteral("1 change from your other device")
                              : QStringLiteral("%1 changes from your other device").arg(arrived);
    save();
    m_syncing = false;
    setState(State::Idle);
    emit synced(true, m_lastNote);
    if (m_again) {
        m_again = false;
        QTimer::singleShot(0, this, &SyncService::sync);
    } else if (m_dirty && m_auto) {
        m_debounce.start();   // an edit arrived during the upload
    }
}

void SyncService::fail(SyncClient::Reply r, const QString& where) {
    Q_UNUSED(where)
    m_syncing = false;
    if (r.status == 0) {
        setState(State::Offline, QStringLiteral("Offline — saved on this device, syncs when you're back."));
    } else if (r.status == 502 || r.status == 503 || r.status == 504) {
        // Caddy answers 502 when ironlog-server itself is down.
        setState(State::Error, QStringLiteral("Can't sync: the server isn't answering. Your data is safe on this device."));
    } else if (r.status == 413) {
        setState(State::Error, QStringLiteral("Can't sync: the log is bigger than the server accepts."));
    } else {
        setState(State::Error, QStringLiteral("Can't sync: the server said %1 (%2). Your data is safe on this device.")
                                   .arg(r.status).arg(r.error().isEmpty() ? QStringLiteral("no details") : r.error()));
    }
    emit synced(false, m_problem);
    if (m_auto) m_retry.start();
    if (m_again) {
        m_again = false;
        QTimer::singleShot(0, this, &SyncService::sync);
    }
}

} // namespace ironlog

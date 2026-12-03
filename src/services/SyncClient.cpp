#include "services/SyncClient.h"

#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkReply>
#include <QPointer>
#include <QRegularExpression>
#include <QSysInfo>
#include <QThread>
#include <QUrl>

#include "core/Sync.h"
#include "services/LogJson.h"
#include "services/LoginKey.h"

namespace ironlog {

namespace {

constexpr int kMaxRounds = 5;         // download→merge→upload tries in one sync
constexpr int kTimeoutMs = 20000;

// merge(x, x) puts a log in the merge's own record order, so two copies with
// the same records give the same bytes.
QByteArray canonical(const Log& log) { return logToJson(sync::merge(log, log).log); }

} // namespace

SyncClient::SyncClient(Controller* controller, Storage storage, QObject* parent)
    : QObject(parent), m_c(controller), m_store(std::move(storage)) {
    m_server = m_store.get("sync/server", QString()).toString();
    m_user = m_store.get("sync/user", QString()).toString();
    m_token = m_store.get("sync/token", QString()).toString();
    m_deviceId = m_store.get("sync/deviceId", QString()).toString();
    m_revision = m_store.get("sync/revision", 0LL).toLongLong();
    m_lastSyncMs = m_store.get("sync/lastSyncMs", 0LL).toLongLong();
    m_dirty = m_store.get("sync/dirty", false).toBool();
    m_takeServerCopy = m_store.get("sync/takeServerCopy", false).toBool();
    m_serverProfileWins = m_store.get("sync/serverProfileWins", false).toBool();
    m_state = signedIn() ? State::Synced : State::SignedOut;

    m_afterChange.setSingleShot(true);
    setTimings(4000, 60000);
    connect(&m_afterChange, &QTimer::timeout, this, [this] { startSync(false); });
    connect(&m_poll, &QTimer::timeout, this, [this] { startSync(false); });

    // Every change to the log — except the ones a merge just made — is news
    // for the server.
    connect(m_c, &Controller::logChanged, this, [this] {
        if (m_applying || !signedIn()) return;
        if (!m_dirty) { m_dirty = true; save(); }
        if (m_syncing) m_again = true;
        else m_afterChange.start();
    });

    if (signedIn()) {
        m_poll.start();
        QTimer::singleShot(0, this, [this] { startSync(false); });   // catch up at start
    }
}

void SyncClient::setTimings(int afterChangeMs, int pollMs) {
    m_afterChange.setInterval(afterChangeMs);
    m_poll.setInterval(pollMs);
}

QString SyncClient::normalServer(const QString& typed) {
    QString s = typed.trimmed();
    if (s.isEmpty()) return s;
    if (!s.contains("://")) s.prepend("https://");
    // Only the address of the server: people paste the web app's link
    // (".../app/") or a page of it, and the API is at the root.
    const int host = s.indexOf("://") + 3;
    const int cut = s.indexOf(QRegularExpression("[/?#]"), host);
    if (cut >= 0) s.truncate(cut);
    return s;
}

QString SyncClient::deviceName() {
    const QString os = QSysInfo::productType();
    QString base = os == "windows" ? "Windows PC" : os == "android" ? "Android phone" : os == "macos" ? "Mac"
                 : os == "ios" ? "iPhone" : (os == "wasm" || os == "browser") ? "Web browser" : "Linux PC";
#ifdef Q_OS_WASM
    base = "Web browser";
#endif
    const QString host = QSysInfo::machineHostName();
    const bool named = !host.isEmpty() && host != "localhost" && base.endsWith("PC");
    return named ? base + " · " + host : base;
}

QString SyncClient::lastServer() const { return m_store.get("sync/lastServer", QString()).toString(); }

void SyncClient::save() {
    m_store.set("sync/server", m_server);
    m_store.set("sync/user", m_user);
    m_store.set("sync/token", m_token);
    m_store.set("sync/deviceId", m_deviceId);
    m_store.set("sync/revision", m_revision);
    m_store.set("sync/lastSyncMs", m_lastSyncMs);
    m_store.set("sync/dirty", m_dirty);
    m_store.set("sync/takeServerCopy", m_takeServerCopy);
    m_store.set("sync/serverProfileWins", m_serverProfileWins);
}

void SyncClient::setState(State s, const QString& error) {
    m_state = s;
    m_error = error;
    emit changed();
}

// ---- HTTP ---------------------------------------------------------------------

// One request. `reply` gets the HTTP status (0 = no answer at all), the JSON
// body and Retry-After. Branch on the STATUS, never on reply->error():
// a 409 is an answer, not a failure (TickTimer lesson, arc42 §8.3).
void SyncClient::call(const QByteArray& method, const QString& path, const QJsonObject& body, bool withToken, Reply reply) {
    QNetworkRequest request(QUrl(m_server + path));
    request.setTransferTimeout(kTimeoutMs);
    request.setRawHeader("Accept", "application/json");
    if (withToken) request.setRawHeader("Authorization", "Bearer " + m_token.toLatin1());
    QByteArray bytes;
    if (method == "POST" || method == "PUT") {
        bytes = QJsonDocument(body).toJson(QJsonDocument::Compact);
        request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    }
    m_net.clearConnectionCache();   // a kept-alive connection the server already closed looks like "offline"
    QNetworkReply* r = m_net.sendCustomRequest(request, method, bytes);
    connect(r, &QNetworkReply::finished, this, [r, reply = std::move(reply)] {
        r->deleteLater();
        const int status = r->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        const QJsonObject json = QJsonDocument::fromJson(r->readAll()).object();
        reply(status, json, r->rawHeader("Retry-After").toInt());
    });
}

// ---- join and sign in -----------------------------------------------------------

void SyncClient::join(const QString& server, const QString& invite, const QString& username, const QString& password) {
    authenticate(true, server, invite, username, password);
}

void SyncClient::signIn(const QString& server, const QString& username, const QString& password) {
    authenticate(false, server, {}, username, password);
}

void SyncClient::finishAuth(const QString& code, int wait, bool joined) {
    m_authBusy = false;
    emit changed();
    emit authDone(code, wait, joined);
}

void SyncClient::authenticate(bool joining, const QString& server, const QString& invite, const QString& username,
                              const QString& password) {
    if (m_authBusy) return;
    if (signedIn()) forget();
    m_server = normalServer(server);
    const QString name = auth::normalUsername(username);
    if (m_server.isEmpty() || !QUrl(m_server).isValid()) return finishAuth("offline", 0, joining);
    if (!auth::validUsername(name)) return finishAuth("bad_username", 0, joining);
    m_authBusy = true;
    emit changed();

    // Stretching the password takes a second or two: do it off the UI thread
    // where there are threads (not in the single-threaded web build).
    auto derive = [this, joining, invite, name, password](const QString& salt, int iterations) {
        QPointer<SyncClient> self(this);
        auto done = [self, joining, invite, name, salt, iterations](const QString& key) {
            if (self) self->sendAuth(joining, invite, name, salt, iterations, key);
        };
#if QT_CONFIG(thread) && !defined(Q_OS_WASM)
        QThread* worker = QThread::create([password, salt, iterations, done] {
            const QString key = auth::loginKey(password, salt, iterations);
            QMetaObject::invokeMethod(QCoreApplication::instance(), [done, key] { done(key); }, Qt::QueuedConnection);
        });
        connect(worker, &QThread::finished, worker, &QObject::deleteLater);
        worker->start();
#else
        // Let the screen draw "Signing in…" first.
        QTimer::singleShot(60, this, [password, salt, iterations, done] { done(auth::loginKey(password, salt, iterations)); });
#endif
    };

    if (joining) {
        // A new account: this device makes the salt.
        derive(QString::fromLatin1(auth::b64(auth::randomBytes(16))), auth::kIterations);
        return;
    }
    call("GET", "/prelogin?user=" + QString::fromLatin1(QUrl::toPercentEncoding(name)), {}, false,
         [this, derive](int status, const QJsonObject& json, int) {
             if (status == 0) return finishAuth("offline", 0, false);
             const int iterations = json.value("iterations").toInt();
             if (status != 200 || json.value("kdf").toString() != "pbkdf2-sha256" || iterations < 1 || iterations > 5000000)
                 return finishAuth("server", 0, false);
             derive(json.value("salt").toString(), iterations);
         });
}

void SyncClient::sendAuth(bool joining, const QString& invite, const QString& username, const QString& salt,
                          int iterations, const QString& key) {
    QJsonObject body{{"username", username}, {"loginKey", key}, {"device", deviceName()}};
    if (joining) {
        body.insert("invite", invite.trimmed());
        body.insert("salt", salt);
        body.insert("iterations", iterations);
    }
    call("POST", joining ? "/register" : "/login", body, false,
         [this, joining, username](int status, const QJsonObject& json, int retryAfter) {
             if (status == 0) return finishAuth("offline", 0, joining);
             if (status == 429) return finishAuth("wait", retryAfter > 0 ? retryAfter : 60, joining);
             if (status != 200 && status != 201) {
                 const QString code = json.value("error").toString();
                 const bool known = code == "bad_invite" || code == "username_taken" || code == "bad_username" || code == "wrong_login";
                 return finishAuth(known ? code : "server", 0, joining);
             }
             // Signed in.
             const QString before = m_store.get("sync/lastUser", QString()).toString();
             m_user = json.value("username").toString(username);
             m_token = json.value("token").toString();
             m_deviceId = json.value("deviceId").toString();
             m_revision = 0;
             m_lastSyncMs = 0;
             m_dirty = true;
             // Someone ELSE used this device before: their log must not flow
             // into this account. The first sync takes the server's copy.
             m_takeServerCopy = !before.isEmpty() && before != m_user;
             m_serverProfileWins = !joining;
             m_store.set("sync/lastUser", m_user);
             m_store.set("sync/lastServer", m_server);
             save();
             m_poll.start();
             setState(State::Synced);
             finishAuth({}, 0, joining);
             startSync(false);
         });
}

void SyncClient::forget() {
    m_token.clear();
    m_deviceId.clear();
    m_revision = 0;
    m_dirty = false;
    m_devices.clear();
    m_poll.stop();
    m_afterChange.stop();
    save();
    setState(State::SignedOut);
}

void SyncClient::signOut() {
    if (!signedIn()) return;
    // Tell the server (best effort: offline, the token just stays unused), then forget it here.
    call("POST", "/logout", {}, true, [](int, const QJsonObject&, int) {});
    forget();
}

void SyncClient::refreshDevices() {
    if (!signedIn()) return;
    call("GET", "/account", {}, true, [this](int status, const QJsonObject& json, int) {
        if (status == 401) { forget(); emit signedOutByServer(); return; }
        if (status != 200) return;
        m_devices.clear();
        for (const QJsonValue& v : json.value("devices").toArray()) {
            const QJsonObject d = v.toObject();
            m_devices.append({{"id", d.value("id").toString()}, {"name", d.value("name").toString()},
                              {"lastSeenAt", d.value("lastSeenAt").toDouble()}, {"current", d.value("current").toBool()}});
        }
        emit changed();
    });
}

void SyncClient::revokeDevice(const QString& id) {
    if (!signedIn()) return;
    call("DELETE", "/devices/" + id, {}, true, [this](int, const QJsonObject&, int) { refreshDevices(); });
}

// ---- sync -------------------------------------------------------------------------

void SyncClient::syncNow() { startSync(true); }

void SyncClient::startSync(bool byHand) {
    if (!signedIn() || m_authBusy) return;
    if (m_syncing) { m_again = true; m_byHand = m_byHand || byHand; return; }
    m_syncing = true;
    m_byHand = byHand;
    m_again = false;
    m_round = 0;
    m_fromRemote = 0;
    m_afterChange.stop();
    setState(State::Syncing);
    download();
}

void SyncClient::endSync(State state, const QString& error, int fromRemote) {
    m_syncing = false;
    const bool byHand = m_byHand;
    if (state == State::Synced) {
        m_lastSyncMs = m_c->nowMs();
        save();
    }
    setState(state, error);
    if (state == State::Synced) emit synced(fromRemote, byHand);
    if (state == State::Synced && m_again) m_afterChange.start();
}

void SyncClient::download() {
    if (++m_round > kMaxRounds) return endSync(State::Error, "Another device keeps writing. It will try again soon.");
    const QString have = m_revision > 0 && !m_takeServerCopy ? "?have=" + QString::number(m_revision) : QString();
    call("GET", "/log" + have, {}, true, [this](int status, const QJsonObject& json, int) {
        if (status == 0) return endSync(State::Offline);
        if (status == 401) { m_syncing = false; forget(); emit signedOutByServer(); return; }
        if (status == 204) {
            // The server still has what we last saw.
            if (!m_dirty) return endSync(State::Synced);
            return upload(logToJson(m_c->log()));
        }
        if (status != 200) return endSync(State::Error, "The server answered with an error (" + QString::number(status) + ").");

        const qint64 revision = static_cast<qint64>(json.value("revision").toDouble());
        const QByteArray data = json.value("data").toString().toUtf8();
        m_revision = revision;

        if (revision == 0 || data.isEmpty()) {
            // Nothing on the server yet: a new account, or a new server.
            // Our log goes UP; an empty copy never comes down over it.
            if (m_takeServerCopy) {
                m_takeServerCopy = false;
                m_c->store().keepCopy("before-" + m_user);
                m_applying = true;
                m_c->changeQuietly([](Log& log) { log = Log{}; });
                m_applying = false;
            }
            m_serverProfileWins = false;
            return upload(logToJson(m_c->log()));
        }

        ParseResult parsed = logFromJson(data, m_c->catalog());
        if (parsed.status != ParseResult::Status::Ok)
            return endSync(State::Error, "The copy on the server can't be read. Nothing was changed here.");
        const Log& remote = parsed.log;

        Log merged;
        if (m_takeServerCopy) {
            m_c->store().keepCopy("before-" + m_user);   // the other person's log, kept aside
            merged = remote;
            m_fromRemote = 0;
        } else {
            sync::MergeResult result = sync::merge(m_c->log(), remote, m_lastSyncMs > 0 ? m_lastSyncMs : -1);
            merged = std::move(result.log);
            m_fromRemote += result.fromRemote;
            // Signing in to an existing account: its profile is the real one,
            // unless this device was already set up and the server's is blank.
            if (m_serverProfileWins && remote.profile.onboarded) merged.profile = remote.profile;
        }
        m_takeServerCopy = false;
        m_serverProfileWins = false;

        const QByteArray mergedBytes = canonical(merged);
        if (mergedBytes != canonical(m_c->log())) {
            m_applying = true;
            m_c->changeQuietly([&](Log& log) { log = merged; });
            m_applying = false;
        }
        if (mergedBytes == canonical(remote)) {
            // The server already has everything.
            m_dirty = false;
            return endSync(State::Synced, {}, m_fromRemote);
        }
        upload(logToJson(merged));
    });
}

void SyncClient::upload(const QByteArray& data) {
    const QJsonObject body{{"baseRevision", static_cast<double>(m_revision)}, {"data", QString::fromUtf8(data)}};
    m_again = false;   // this upload carries every change made so far
    call("PUT", "/log", body, true, [this](int status, const QJsonObject& json, int) {
        if (status == 0) return endSync(State::Offline);
        if (status == 401) { m_syncing = false; forget(); emit signedOutByServer(); return; }
        if (status == 409) {   // another device wrote first: get it, merge, try again
            m_revision = 0;
            return download();
        }
        if (status == 413) return endSync(State::Error, "The log is too big for the server.");
        if (status != 200) return endSync(State::Error, "The server answered with an error (" + QString::number(status) + ").");
        m_revision = static_cast<qint64>(json.value("revision").toDouble());
        m_dirty = m_again;     // changed again while uploading? stays dirty
        endSync(State::Synced, {}, m_fromRemote);
    });
}

} // namespace ironlog

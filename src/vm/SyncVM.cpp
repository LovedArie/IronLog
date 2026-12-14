#include "vm/SyncVM.h"

#include <QFile>
#include <QSet>
#include <QTimer>
#include <QUrl>

#ifdef Q_OS_WASM
#include <emscripten.h>
#endif

#include "services/LoginKey.h"
#include "vm/Prefs.h"

using namespace ironlog;

namespace {

QString ago(qint64 thenMs, qint64 nowMs) {
    if (thenMs <= 0) return QStringLiteral("not yet");
    const qint64 minutes = (nowMs - thenMs) / 60000;
    if (minutes < 1) return QStringLiteral("just now");
    if (minutes < 60) return QStringLiteral("%1 min ago").arg(minutes);
    if (minutes < 48 * 60) return QStringLiteral("%1 h ago").arg(minutes / 60);
    return QStringLiteral("%1 days ago").arg(minutes / (60 * 24));
}

// The bundled list of common and leaked passwords (data/common-passwords.txt),
// lowercase, one per line. The check runs here because the password never
// reaches the server (arc42 §8.8).
const QSet<QString>& commonPasswords() {
    static const QSet<QString> set = [] {
        QSet<QString> out;
        QFile f(QStringLiteral(":/data/common-passwords.txt"));
        if (f.open(QIODevice::ReadOnly))
            for (const QByteArray& line : f.readAll().split('\n'))
                if (!line.trimmed().isEmpty()) out.insert(QString::fromUtf8(line.trimmed()).toLower());
        return out;
    }();
    return set;
}

} // namespace

SyncVM::SyncVM(QObject* parent) : QObject(parent) {
    Prefs* prefs = Prefs::instance();
    m_client = new SyncClient(Controller::instance(),
                              {[prefs](const QString& k, const QVariant& fallback) { return prefs->get(k, fallback); },
                               [prefs](const QString& k, const QVariant& v) { prefs->set(k, v); }},
                              this);
    connect(m_client, &SyncClient::changed, this, &SyncVM::changed);
    connect(m_client, &SyncClient::authDone, this, &SyncVM::authDone);
    connect(m_client, &SyncClient::synced, this, &SyncVM::synced);
    connect(m_client, &SyncClient::signedOutByServer, this, &SyncVM::signedOutByServer);
    // "2 min ago" grows old by itself.
    auto* tick = new QTimer(this);
    tick->start(30000);
    connect(tick, &QTimer::timeout, this, &SyncVM::changed);
}

SyncVM* SyncVM::create(QQmlEngine*, QJSEngine*) { return new SyncVM; }

QString SyncVM::state() const {
    switch (m_client->state()) {
    case SyncClient::State::SignedOut: return QStringLiteral("signedOut");
    case SyncClient::State::Synced:    return QStringLiteral("synced");
    case SyncClient::State::Syncing:   return QStringLiteral("syncing");
    case SyncClient::State::Offline:   return QStringLiteral("offline");
    case SyncClient::State::Error:     return QStringLiteral("error");
    }
    return {};
}

QString SyncVM::icon() const {
    switch (m_client->state()) {
    case SyncClient::State::SignedOut: return QStringLiteral("○");
    case SyncClient::State::Syncing:   return QStringLiteral("◌");
    case SyncClient::State::Error:     return QStringLiteral("▲");
    default:                           return QStringLiteral("●");
    }
}

QString SyncVM::shortStatus() const {
    switch (m_client->state()) {
    case SyncClient::State::SignedOut: return QStringLiteral("○ This device only");
    case SyncClient::State::Synced:    return QStringLiteral("● Synced");
    case SyncClient::State::Syncing:   return QStringLiteral("◌ Syncing…");
    case SyncClient::State::Offline:   return QStringLiteral("● Offline");
    case SyncClient::State::Error:     return QStringLiteral("▲ Can't sync");
    }
    return {};
}

QString SyncVM::statusText() const {
    switch (m_client->state()) {
    case SyncClient::State::SignedOut: return QStringLiteral("This device only");
    case SyncClient::State::Synced:
        return QStringLiteral("Synced · %1").arg(ago(m_client->lastSyncMs(), Controller::instance()->nowMs()));
    case SyncClient::State::Syncing:   return QStringLiteral("Syncing…");
    case SyncClient::State::Offline:   return QStringLiteral("Offline — saved on this device, syncs when you're back");
    case SyncClient::State::Error:
        return QStringLiteral("Can't sync: %1 Your data is safe on this device.")
            .arg(m_client->error().isEmpty() ? QStringLiteral("server unreachable.") : m_client->error());
    }
    return {};
}

QString SyncVM::server() const { return QUrl(m_client->server()).authority(); }

// What to put in the Server row before the user types anything:
// the web app lives on its server; other devices remember the last one.
QString SyncVM::suggestedServer() const {
#ifdef Q_OS_WASM
    const QString origin = QString::fromUtf8(emscripten_run_script_string("window.location.origin"));
    if (origin.startsWith("http")) return origin;
#endif
    const QString last = m_client->lastServer();
    if (!last.isEmpty()) return last;
#ifdef IRONLOG_DEFAULT_SERVER
    return QStringLiteral(IRONLOG_DEFAULT_SERVER);
#else
    return {};
#endif
}

QVariantList SyncVM::devices() const {
    QVariantList out;
    const qint64 now = Controller::instance()->nowMs();
    for (QVariantMap d : m_client->devices()) {
        const bool current = d.value("current").toBool();
        d.insert("when", current ? QStringLiteral("now")
                                 : QStringLiteral("Last synced %1").arg(ago(d.value("lastSeenAt").toLongLong(), now)));
        if (current) out.prepend(d);
        else out.append(d);
    }
    return out;
}

int SyncVM::minPassword() const { return auth::kMinPasswordLength; }

void SyncVM::signIn(const QString& server, const QString& username, const QString& password) {
    m_client->signIn(server, username, password);
}
void SyncVM::join(const QString& server, const QString& invite, const QString& username, const QString& password) {
    m_client->join(server, invite, username, password);
}
void SyncVM::signOut() { m_client->signOut(); }
void SyncVM::syncNow() { m_client->syncNow(); }
void SyncVM::refreshDevices() { m_client->refreshDevices(); }
void SyncVM::revokeDevice(const QString& id) { m_client->revokeDevice(id); }

bool SyncVM::passwordTooCommon(const QString& password) const {
    const QString p = password.toLower();
    if (commonPasswords().contains(p)) return true;
    // One character repeated, or one short piece repeated ("abcabcabcabcabc").
    for (int piece = 1; piece <= 4 && piece < p.size(); ++piece) {
        bool repeats = true;
        for (int i = piece; i < p.size() && repeats; ++i) repeats = p[i] == p[i - piece];
        if (repeats) return true;
    }
    // A straight run ("123456789012345", "abcdefghijklmno").
    bool run = p.size() > 1;
    for (int i = 1; i < p.size() && run; ++i) {
        const int step = p[i].unicode() - p[i - 1].unicode();
        run = step == 1 || (p[i - 1] == u'9' && p[i] == u'0');
    }
    return run;
}

QString SyncVM::passwordProblem(const QString& password) const {
    if (password.isEmpty()) return QStringLiteral("%1 characters or more. Length matters more than symbols.").arg(auth::kMinPasswordLength);
    if (password.size() < auth::kMinPasswordLength)
        return QStringLiteral("%1 of %2 characters").arg(password.size()).arg(auth::kMinPasswordLength);
    if (password.size() > auth::kMaxPasswordLength) return QStringLiteral("▲ Too long: %1 characters at most.").arg(auth::kMaxPasswordLength);
    if (passwordTooCommon(password)) return QStringLiteral("▲ Too common: it's on a list of leaked passwords. Pick another.");
    return {};
}

QString SyncVM::usernameProblem(const QString& username) const {
    const QString name = auth::normalUsername(username);
    if (name.isEmpty()) return {};
    if (name.size() < 3) return QStringLiteral("3 characters or more");
    if (!auth::validUsername(name)) return QStringLiteral("▲ Use letters a–z, numbers, - and _ only (3 to 32).");
    return {};
}

QString SyncVM::errorText(const QString& code) const {
    if (code == "wrong_login")    return QStringLiteral("Wrong username or password.");
    if (code == "wait")           return QStringLiteral("Too many tries. Wait a minute.");
    if (code == "bad_invite")     return QStringLiteral("That invite code doesn't work. Ask the server admin for a new one.");
    if (code == "username_taken") return QStringLiteral("That username is taken. Try another.");
    if (code == "bad_username")   return QStringLiteral("That username can't be used. Letters a–z, numbers, - and _ only.");
    if (code == "server")         return QStringLiteral("The server answered in a way this app doesn't understand. Check the server address.");
    return QStringLiteral("Can't reach the server — check your connection.");
}

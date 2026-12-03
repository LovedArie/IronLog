#include "vm/AccountVM.h"

#include <QDateTime>
#include <QUrl>

#include "services/LoginKey.h"

using namespace ironlog;
using State = SyncService::State;

namespace {

// "just now", "2 min ago", "3 h ago", "Mon 23 Nov"
QString ago(qint64 ms) {
    if (ms <= 0) return QStringLiteral("never");
    const qint64 s = (QDateTime::currentMSecsSinceEpoch() - ms) / 1000;
    if (s < 60) return QStringLiteral("just now");
    if (s < 3600) return QStringLiteral("%1 min ago").arg(s / 60);
    if (s < 24 * 3600) return QStringLiteral("%1 h ago").arg(s / 3600);
    return QDateTime::fromMSecsSinceEpoch(ms).toString(QStringLiteral("ddd d MMM"));
}

} // namespace

AccountVM::AccountVM(QObject* parent) : QObject(parent), m_s(SyncService::instance()) {
    if (!m_s) return;
    connect(m_s, &SyncService::changed, this, &AccountVM::changed);
    connect(m_s, &SyncService::devicesChanged, this, &AccountVM::devicesChanged);
    connect(m_s, &SyncService::synced, this, &AccountVM::synced);
    connect(m_s, &SyncService::accountDone, this, [this](const QString& code, int retryAfter) {
        emit accountDone(code, retryAfter, errorText(code, retryAfter));
    });
    m_tick.setInterval(30 * 1000);
    connect(&m_tick, &QTimer::timeout, this, &AccountVM::changed);
    m_tick.start();
}

AccountVM* AccountVM::create(QQmlEngine*, QJSEngine*) { return new AccountVM; }

QString AccountVM::status() const {
    if (!m_s || !m_s->signedIn()) return QStringLiteral("signedOut");
    switch (m_s->state()) {
    case State::Syncing: return QStringLiteral("syncing");
    case State::Offline: return QStringLiteral("offline");
    case State::Error: return QStringLiteral("error");
    default: return QStringLiteral("synced");
    }
}

QString AccountVM::serverHost() const {
    const QUrl url(m_s ? m_s->server() : QString());
    return url.port() > 0 ? QStringLiteral("%1:%2").arg(url.host()).arg(url.port()) : url.host();
}

QString AccountVM::serverUrl() const {
    if (m_s && !m_s->server().isEmpty()) return m_s->server();
    return QStringLiteral(IRONLOG_DEFAULT_SERVER);   // set at build time (docs/ROLLOUT.md Stage 3)
}

QString AccountVM::icon() const {
    const QString s = status();
    if (s == "synced") return QStringLiteral("●");
    if (s == "syncing") return QStringLiteral("◌");
    if (s == "offline") return QStringLiteral("●");
    if (s == "error") return QStringLiteral("▲");
    return QStringLiteral("○");
}

QString AccountVM::tone() const {
    const QString s = status();
    if (s == "synced") return m_s->lastSyncMs() > 0 ? QStringLiteral("on") : QStringLiteral("muted");
    if (s == "syncing") return QStringLiteral("info");
    if (s == "error") return QStringLiteral("danger");
    return QStringLiteral("muted");
}

QString AccountVM::shortStatus() const {
    const QString s = status();
    if (s == "synced") return icon() + (m_s->lastSyncMs() > 0 ? QStringLiteral(" Synced") : QStringLiteral(" Not synced yet"));
    if (s == "syncing") return icon() + QStringLiteral(" Syncing…");
    if (s == "offline") return icon() + QStringLiteral(" Offline");
    if (s == "error") return icon() + QStringLiteral(" Can't sync");
    return icon() + QStringLiteral(" This phone only");
}

QString AccountVM::statusText() const {
    const QString s = status();
    if (s == "synced") return m_s->lastSyncMs() > 0 ? QStringLiteral("Synced · %1").arg(ago(m_s->lastSyncMs()))
                                                     : QStringLiteral("Not synced yet");
    if (s == "syncing") return QStringLiteral("Syncing…");
    if (s == "offline") return QStringLiteral("Offline — saved on this phone, syncs when you're back");
    if (s == "error") return m_s->problem();
    return QStringLiteral("This phone only");
}

QVariantList AccountVM::devices() const {
    QVariantList out;
    if (!m_s) return out;
    for (const SyncService::DeviceInfo& d : m_s->devices())
        out << QVariantMap{{"id", d.id},
                           {"label", d.label},
                           {"thisDevice", d.thisDevice},
                           {"seen", d.thisDevice ? QStringLiteral("This device · now")
                                                 : QStringLiteral("Last synced %1").arg(ago(d.lastSeen.toMSecsSinceEpoch()))}};
    return out;
}

void AccountVM::signIn(const QString& server, const QString& user, const QString& password) {
    if (m_s) m_s->signIn(server, user, password);
}
void AccountVM::join(const QString& server, const QString& invite, const QString& user, const QString& password) {
    if (!m_s) return;
    if (m_s->leakedList().isEmpty()) m_s->setLeakedList(leaked());
    m_s->join(server, invite, user, password);
}
void AccountVM::signOut() { if (m_s) m_s->signOut(); }
void AccountVM::syncNow() { if (m_s) m_s->syncNow(); }
void AccountVM::refreshDevices() { if (m_s) m_s->refreshDevices(); }
void AccountVM::revokeDevice(const QString& id) { if (m_s) m_s->revokeDevice(id); }

const QSet<QString>& AccountVM::leaked() {
    static const QSet<QString> list = login::loadLeaked(QStringLiteral(":/data/common-passwords.txt"));
    return list;
}

QVariantMap AccountVM::passwordHint(const QString& password, const QString& username) {
    const int n = login::length(password);
    switch (login::check(password, username, leaked())) {
    case login::Problem::TooShort:
        return {{"ok", false}, {"bad", false},
                {"text", QStringLiteral("%1 of %2 characters · a few random words work well").arg(n).arg(login::kMinPassword)}};
    case login::Problem::TooLong:
        return {{"ok", false}, {"bad", true}, {"text", QStringLiteral("▲ %1 characters at most").arg(login::kMaxPassword)}};
    case login::Problem::Leaked:
        return {{"ok", false}, {"bad", true},
                {"text", QStringLiteral("▲ Too common: it's on a list of leaked passwords. Pick another.")}};
    case login::Problem::LooksLikeUsername:
        return {{"ok", false}, {"bad", true}, {"text", QStringLiteral("▲ That's your username repeated. Pick another.")}};
    case login::Problem::None:
        break;
    }
    return {{"ok", true}, {"bad", false}, {"text", QStringLiteral("✓ %1 characters").arg(n)}};
}

QVariantMap AccountVM::usernameHint(const QString& username) const {
    if (username.trimmed().isEmpty() || login::validUsername(username))
        return {{"ok", login::validUsername(username)}, {"bad", false}, {"text", QString()}};
    return {{"ok", false}, {"bad", true}, {"text", QStringLiteral("▲ 3–32 characters: letters, digits, . _ -")}};
}

QString AccountVM::errorText(const QString& code, int retryAfter) const {
    if (code.isEmpty()) return {};
    if (code == "wrong") return QStringLiteral("Wrong username or password.");
    if (code == "brake")
        return retryAfter > 60 ? QStringLiteral("Too many tries. Wait %1 minutes.").arg((retryAfter + 59) / 60)
                               : QStringLiteral("Too many tries. Wait a minute.");
    if (code == "network") return QStringLiteral("Can't reach the server — check your connection.");
    if (code == "bad_invite") return QStringLiteral("That invite code doesn't work. Ask the server admin for a new one.");
    if (code == "taken") return QStringLiteral("That username is taken. Try another.");
    if (code == "bad_username") return QStringLiteral("Usernames are 3–32 characters: letters, digits, . _ -");
    if (code == "weak") return QStringLiteral("Pick a longer or less common password.");
    if (code == "bad_server") return QStringLiteral("That server address doesn't look right. Example: ironlog.example.com");
    if (code == "other_owner")
        return QStringLiteral("This device holds %1's log. Sign in as %1 here.").arg(boundUser());
    return QStringLiteral("The server couldn't do that just now. Try again in a minute.");
}

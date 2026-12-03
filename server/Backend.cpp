#include "Backend.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>

#include "services/LoginKey.h"

namespace ironlog::server {

namespace {

constexpr int kVerifierIterations = 10000;   // the login key is already random; this is a second lock
constexpr int kMaxDevicesPerUser = 20;

QJsonObject readObject(const QString& path, bool* ok) {
    QFile f(path);
    if (!f.exists()) { *ok = true; return {}; }
    if (!f.open(QIODevice::ReadOnly)) { *ok = false; return {}; }
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    *ok = doc.isObject();
    return doc.object();
}

bool writeObject(const QString& path, const QJsonObject& object) {
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return false;
    const QByteArray bytes = QJsonDocument(object).toJson(QJsonDocument::Indented);
    return f.write(bytes) == bytes.size() && f.commit();
}

QJsonObject bodyOf(const Request& r) { return QJsonDocument::fromJson(r.body).object(); }

QString hashOf(const QString& token) {
    return QString::fromLatin1(QCryptographicHash::hash(token.toLatin1(), QCryptographicHash::Sha256).toHex());
}

Response unauthorized() { return Response::error(401, "unauthorized"); }

} // namespace

Backend::Backend(QString dataDir, QString invite, QString version)
    : m_dir(std::move(dataDir)), m_invite(std::move(invite)), m_version(std::move(version)) {}

bool Backend::open(QString* error) {
    if (!QDir().mkpath(m_dir + "/logs")) {
        *error = "can't create " + m_dir;
        return false;
    }
    bool ok = false;
    const QJsonObject accounts = readObject(m_dir + "/accounts.json", &ok);
    if (!ok) { *error = "accounts.json is not readable JSON"; return false; }
    m_users = accounts.value("users").toObject();
    m_secret = auth::unb64(accounts.value("secret").toString().toLatin1());

    const QJsonObject devices = readObject(m_dir + "/devices.json", &ok);
    if (!ok) { *error = "devices.json is not readable JSON"; return false; }
    for (const QJsonValue& d : devices.value("devices").toArray()) m_devices.append(d.toObject());

    if (m_secret.isEmpty()) {
        m_secret = auth::randomBytes(32);
        if (!saveAccounts()) { *error = "can't write to " + m_dir; return false; }
    }
    return true;
}

bool Backend::saveAccounts() {
    return writeObject(m_dir + "/accounts.json",
                       {{"secret", QString::fromLatin1(auth::b64(m_secret))}, {"users", m_users}});
}

bool Backend::saveDevices() {
    QJsonArray list;
    for (const QJsonObject& d : m_devices) list.append(d);
    return writeObject(m_dir + "/devices.json", {{"devices", list}});
}

QString Backend::logPath(const QString& user) const { return m_dir + "/logs/" + user + ".json"; }

QStringList Backend::usernames() const { return m_users.keys(); }

// ---- routing ---------------------------------------------------------------

Response Backend::handle(const Request& r) {
    const QString& p = r.path;
    const QByteArray& m = r.method;
    if (p == "/version")  return m == "GET" ? version() : Response::error(405, "method_not_allowed");
    if (p == "/prelogin") return m == "GET" ? prelogin(r) : Response::error(405, "method_not_allowed");
    if (p == "/register") return m == "POST" ? registerUser(r) : Response::error(405, "method_not_allowed");
    if (p == "/login")    return m == "POST" ? login(r) : Response::error(405, "method_not_allowed");
    if (p == "/logout")   return m == "POST" ? logout(r) : Response::error(405, "method_not_allowed");
    if (p == "/account")  return m == "GET" ? account(r) : Response::error(405, "method_not_allowed");
    if (p == "/password") return m == "POST" ? changePassword(r) : Response::error(405, "method_not_allowed");
    if (p == "/log") {
        if (m == "GET") return getLog(r);
        if (m == "PUT") return putLog(r);
        return Response::error(405, "method_not_allowed");
    }
    if (p.startsWith("/devices/"))
        return m == "DELETE" ? revokeDevice(r, p.mid(9)) : Response::error(405, "method_not_allowed");
    return Response::error(404, "not_found");
}

Response Backend::version() const {
    return Response::json(200, {{"name", "ironlog-server"}, {"version", m_version}, {"protocol", 1},
                                {"registration", m_invite.isEmpty() ? "closed" : "invite"}});
}

// ---- accounts ---------------------------------------------------------------

// What the device needs BEFORE it can log in: the salt and the stretch count.
// An unknown name gets a stable made-up salt, so this endpoint doesn't tell
// who has an account.
Response Backend::prelogin(const Request& r) {
    const QString name = auth::normalUsername(r.query.queryItemValue("user"));
    if (!auth::validUsername(name)) return Response::error(400, "bad_username");
    const QJsonObject user = m_users.value(name).toObject();
    if (!user.isEmpty())
        return Response::json(200, {{"kdf", "pbkdf2-sha256"}, {"salt", user.value("salt")},
                                    {"iterations", user.value("iterations")}});
    const QByteArray fake = QMessageAuthenticationCode::hash(name.toUtf8(), m_secret, QCryptographicHash::Sha256).left(16);
    return Response::json(200, {{"kdf", "pbkdf2-sha256"}, {"salt", QString::fromLatin1(auth::b64(fake))},
                                {"iterations", auth::kIterations}});
}

void Backend::setVerifier(QJsonObject& user, const QString& loginKey) const {
    const QByteArray salt = auth::randomBytes(16);
    const QByteArray verifier = auth::pbkdf2Sha256(auth::unb64(loginKey.toLatin1()), salt, kVerifierIterations);
    user.insert("verifierSalt", QString::fromLatin1(auth::b64(salt)));
    user.insert("verifier", QString::fromLatin1(auth::b64(verifier)));
}

bool Backend::keyMatches(const QJsonObject& user, const QString& loginKey) const {
    // An unknown user still costs the same work, so timing tells nothing.
    const QByteArray salt = user.isEmpty() ? m_secret.left(16) : auth::unb64(user.value("verifierSalt").toString().toLatin1());
    const QByteArray got = auth::pbkdf2Sha256(auth::unb64(loginKey.toLatin1()), salt, kVerifierIterations);
    const QByteArray want = auth::unb64(user.value("verifier").toString().toLatin1());
    return auth::sameBytes(got, want) && !user.isEmpty();
}

int Backend::waitSeconds(const QString& key) {
    const auto it = m_brakes.constFind(key);
    if (it == m_brakes.constEnd() || it->untilMs <= nowMs()) return 0;
    return static_cast<int>((it->untilMs - nowMs() + 999) / 1000);
}

void Backend::wrongTry(const QString& key) {
    // Keep the table small: forget waits that are long over.
    if (m_brakes.size() > 10000) m_brakes.clear();
    Brake& b = m_brakes[key];
    if (b.untilMs && b.untilMs <= nowMs()) b = {};
    if (++b.tries >= kTriesBeforeWait) {
        b.tries = 0;
        b.untilMs = nowMs() + kWaitSeconds * 1000LL;
    }
}

QJsonObject Backend::newDevice(const QString& user, const QString& name, QString* token) {
    *token = QString::fromLatin1(auth::b64(auth::randomBytes(32)));
    QJsonObject d{{"id", QString::fromLatin1(auth::b64(auth::randomBytes(9)))},
                  {"user", user},
                  {"name", name.trimmed().left(40).isEmpty() ? QStringLiteral("Device") : name.trimmed().left(40)},
                  {"tokenHash", hashOf(*token)},
                  {"createdAt", nowMs()},
                  {"lastSeenAt", nowMs()}};
    // Too many devices: the one unused for the longest goes.
    int count = 0, oldest = -1;
    for (int i = 0; i < m_devices.size(); ++i) {
        if (m_devices[i].value("user").toString() != user) continue;
        ++count;
        if (oldest < 0 || m_devices[i].value("lastSeenAt").toDouble() < m_devices[oldest].value("lastSeenAt").toDouble()) oldest = i;
    }
    if (count >= kMaxDevicesPerUser) m_devices.removeAt(oldest);
    m_devices.append(d);
    return d;
}

Response Backend::registerUser(const Request& r) {
    const QJsonObject in = bodyOf(r);
    const QString brake = "register|" + r.clientIp;
    if (const int wait = waitSeconds(brake)) {
        Response res = Response::error(429, "wait");
        res.headers.emplaceBack("Retry-After", QByteArray::number(wait));
        return res;
    }
    // No invite configured = nobody can join. A wrong code counts as a wrong try.
    const QString invite = in.value("invite").toString().trimmed();
    if (m_invite.isEmpty() || !auth::sameBytes(invite.toUtf8().toUpper(), m_invite.toUtf8().toUpper())) {
        wrongTry(brake);
        return Response::error(403, "bad_invite");
    }
    const QString name = auth::normalUsername(in.value("username").toString());
    if (!auth::validUsername(name)) return Response::error(400, "bad_username");
    if (m_users.contains(name)) return Response::error(409, "username_taken");

    const QString salt = in.value("salt").toString();
    const QString key = in.value("loginKey").toString();
    const int iterations = in.value("iterations").toInt();
    if (auth::unb64(salt.toLatin1()).size() < 16 || auth::unb64(key.toLatin1()).size() != 32 || iterations < 100000)
        return Response::error(400, "bad_request");

    QJsonObject user{{"salt", salt}, {"iterations", iterations}, {"createdAt", nowMs()}};
    setVerifier(user, key);
    m_users.insert(name, user);
    QString token;
    const QJsonObject device = newDevice(name, in.value("device").toString(), &token);
    if (!saveAccounts() || !saveDevices()) return Response::error(500, "storage");
    return Response::json(201, {{"username", name}, {"token", token}, {"deviceId", device.value("id")}});
}

Response Backend::login(const Request& r) {
    const QJsonObject in = bodyOf(r);
    const QString name = auth::normalUsername(in.value("username").toString());
    const QString key = in.value("loginKey").toString();
    if (!auth::validUsername(name) || key.isEmpty()) return Response::error(400, "bad_request");

    // The brake counts per account AND per caller, so one person guessing
    // can't lock the real owner out from another address.
    const QString brake = name + "|" + r.clientIp;
    if (const int wait = waitSeconds(brake)) {
        Response res = Response::error(429, "wait");
        res.headers.emplaceBack("Retry-After", QByteArray::number(wait));
        return res;
    }
    if (!keyMatches(m_users.value(name).toObject(), key)) {
        wrongTry(brake);
        return Response::error(401, "wrong_login");   // never says which part was wrong
    }
    m_brakes.remove(brake);
    QString token;
    const QJsonObject device = newDevice(name, in.value("device").toString(), &token);
    if (!saveDevices()) return Response::error(500, "storage");
    return Response::json(200, {{"username", name}, {"token", token}, {"deviceId", device.value("id")}});
}

QJsonObject Backend::deviceFor(const Request& r, int* index) {
    const QString token = r.bearer();
    if (token.isEmpty()) return {};
    const QString hash = hashOf(token);
    for (int i = 0; i < m_devices.size(); ++i) {
        if (!auth::sameBytes(m_devices[i].value("tokenHash").toString().toLatin1(), hash.toLatin1())) continue;
        if (index) *index = i;
        // "Last synced" for the device list; written at most every 5 minutes.
        if (nowMs() - static_cast<qint64>(m_devices[i].value("lastSeenAt").toDouble()) > 5 * 60 * 1000) {
            m_devices[i].insert("lastSeenAt", nowMs());
            saveDevices();
        }
        return m_devices[i];
    }
    return {};
}

Response Backend::logout(const Request& r) {
    int index = -1;
    if (deviceFor(r, &index).isEmpty()) return unauthorized();
    m_devices.removeAt(index);
    return saveDevices() ? Response::empty() : Response::error(500, "storage");
}

Response Backend::account(const Request& r) {
    const QJsonObject me = deviceFor(r);
    if (me.isEmpty()) return unauthorized();
    QJsonArray devices;
    for (const QJsonObject& d : m_devices) {
        if (d.value("user") != me.value("user")) continue;
        devices.append(QJsonObject{{"id", d.value("id")}, {"name", d.value("name")},
                                   {"lastSeenAt", d.value("lastSeenAt")}, {"current", d.value("id") == me.value("id")}});
    }
    return Response::json(200, {{"username", me.value("user")}, {"devices", devices}});
}

Response Backend::revokeDevice(const Request& r, const QString& id) {
    const QJsonObject me = deviceFor(r);
    if (me.isEmpty()) return unauthorized();
    for (int i = 0; i < m_devices.size(); ++i) {
        if (m_devices[i].value("id").toString() != id || m_devices[i].value("user") != me.value("user")) continue;
        m_devices.removeAt(i);
        return saveDevices() ? Response::empty() : Response::error(500, "storage");
    }
    return Response::error(404, "not_found");
}

// New password = new salt + new login key. Every OTHER device is signed out.
Response Backend::changePassword(const Request& r) {
    const QJsonObject me = deviceFor(r);
    if (me.isEmpty()) return unauthorized();
    const QString name = me.value("user").toString();
    const QJsonObject in = bodyOf(r);
    const QString brake = name + "|" + r.clientIp;
    if (const int wait = waitSeconds(brake)) {
        Response res = Response::error(429, "wait");
        res.headers.emplaceBack("Retry-After", QByteArray::number(wait));
        return res;
    }
    QJsonObject user = m_users.value(name).toObject();
    if (!keyMatches(user, in.value("loginKey").toString())) {
        wrongTry(brake);
        return Response::error(401, "wrong_login");
    }
    const QString salt = in.value("newSalt").toString();
    const QString key = in.value("newLoginKey").toString();
    const int iterations = in.value("newIterations").toInt();
    if (auth::unb64(salt.toLatin1()).size() < 16 || auth::unb64(key.toLatin1()).size() != 32 || iterations < 100000)
        return Response::error(400, "bad_request");
    user.insert("salt", salt);
    user.insert("iterations", iterations);
    setVerifier(user, key);
    m_users.insert(name, user);
    for (int i = m_devices.size() - 1; i >= 0; --i)
        if (m_devices[i].value("user").toString() == name && m_devices[i].value("id") != me.value("id")) m_devices.removeAt(i);
    return saveAccounts() && saveDevices() ? Response::empty() : Response::error(500, "storage");
}

bool Backend::resetPassword(const QString& username, const QString& password) {
    const QString name = auth::normalUsername(username);
    if (!m_users.contains(name)) return false;
    QJsonObject user = m_users.value(name).toObject();
    const QString salt = QString::fromLatin1(auth::b64(auth::randomBytes(16)));
    user.insert("salt", salt);
    user.insert("iterations", auth::kIterations);
    setVerifier(user, auth::loginKey(password, salt, auth::kIterations));
    m_users.insert(name, user);
    for (int i = m_devices.size() - 1; i >= 0; --i)
        if (m_devices[i].value("user").toString() == name) m_devices.removeAt(i);
    return saveAccounts() && saveDevices();
}

// ---- the log ----------------------------------------------------------------

// GET /log            → {"revision": n, "data": "…"}   (revision 0 = nothing stored yet)
// GET /log?have=n     → 204 when the server still has revision n (nothing to download)
Response Backend::getLog(const Request& r) {
    const QJsonObject me = deviceFor(r);
    if (me.isEmpty()) return unauthorized();
    bool ok = false;
    const QJsonObject stored = readObject(logPath(me.value("user").toString()), &ok);
    if (!ok) return Response::error(500, "storage");
    const qint64 revision = static_cast<qint64>(stored.value("revision").toDouble());
    if (r.query.hasQueryItem("have") && r.query.queryItemValue("have").toLongLong() == revision && revision > 0)
        return Response::empty();
    return Response::json(200, {{"revision", revision}, {"data", stored.value("data").toString()}});
}

// PUT /log {"baseRevision": n, "data": "…"} → {"revision": n+1}
// 409 + the current revision when someone else wrote first: the device then
// downloads, merges (sync::merge) and tries again.
Response Backend::putLog(const Request& r) {
    const QJsonObject me = deviceFor(r);
    if (me.isEmpty()) return unauthorized();
    const QJsonObject in = bodyOf(r);
    if (!in.value("data").isString() || !in.value("baseRevision").isDouble()) return Response::error(400, "bad_request");
    const QString path = logPath(me.value("user").toString());
    bool ok = false;
    const QJsonObject stored = readObject(path, &ok);
    if (!ok) return Response::error(500, "storage");
    const qint64 revision = static_cast<qint64>(stored.value("revision").toDouble());
    if (static_cast<qint64>(in.value("baseRevision").toDouble()) != revision)
        return Response::json(409, {{"error", "conflict"}, {"revision", revision}});
    QSaveFile f(path);
    const QByteArray bytes = QJsonDocument(QJsonObject{{"revision", revision + 1}, {"data", in.value("data")},
                                                       {"updatedAt", nowMs()}, {"device", me.value("id")}})
                                 .toJson(QJsonDocument::Compact);
    if (!f.open(QIODevice::WriteOnly) || f.write(bytes) != bytes.size() || !f.commit())
        return Response::error(500, "storage");
    return Response::json(200, {{"revision", revision + 1}});
}

} // namespace ironlog::server

#include "Server.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QMessageAuthenticationCode>
#include <QTcpServer>
#include <QUrlQuery>

#include "JsonFile.h"

namespace ironlog::server {

using Status = QHttpServerResponder::StatusCode;
using Method = QHttpServerRequest::Method;

namespace {

constexpr qint64 kSessionIdleMs = 24LL * 60 * 60 * 1000;   // a forgotten session dies after a day

qint64 nowMs() { return QDateTime::currentMSecsSinceEpoch(); }

QHttpServerResponse reply(QJsonObject body, Status status = Status::Ok) {
    body.insert(QStringLiteral("ok"), status == Status::Ok);
    return QHttpServerResponse(body, status);
}

QHttpServerResponse fail(Status status, const char* error, QJsonObject extra = {}) {
    extra.insert(QStringLiteral("error"), QString::fromLatin1(error));
    return reply(extra, status);
}

// The request body as a JSON object; false if it isn't one.
bool bodyObject(const QHttpServerRequest& req, QJsonObject& out) {
    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(req.body(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) return false;
    out = doc.object();
    return true;
}

QString str(const QJsonObject& o, const char* key) { return o.value(QLatin1String(key)).toString(); }

} // namespace

Server::Server(Options options, QObject* parent)
    : QObject(parent), m_opt(std::move(options)),
      m_accounts(QDir(m_opt.dataDir).filePath(QStringLiteral("accounts.json"))),
      m_devices(QDir(m_opt.dataDir).filePath(QStringLiteral("devices.json"))),
      m_logs(QDir(m_opt.dataDir).filePath(QStringLiteral("logs"))) {
    // One line per route. Anything else gets Qt's own 404.
    m_http.route(QStringLiteral("/version"), Method::Get, [this] { return version(); });
    m_http.route(QStringLiteral("/prelogin"), Method::Get,
                 [this](const QHttpServerRequest& r) { return prelogin(r); });
    m_http.route(QStringLiteral("/register"), Method::Post,
                 [this](const QHttpServerRequest& r) { return registerAccount(r); });
    m_http.route(QStringLiteral("/login"), Method::Post, [this](const QHttpServerRequest& r) { return login(r); });
    m_http.route(QStringLiteral("/session"), Method::Post, [this](const QHttpServerRequest& r) { return session(r); });
    m_http.route(QStringLiteral("/logout"), Method::Post, [this](const QHttpServerRequest& r) { return logout(r); });
    m_http.route(QStringLiteral("/devices"), Method::Get, [this](const QHttpServerRequest& r) { return devices(r); });
    m_http.route(QStringLiteral("/devices/revoke"), Method::Post,
                 [this](const QHttpServerRequest& r) { return revokeDevice(r); });
    m_http.route(QStringLiteral("/log"), Method::Get, [this](const QHttpServerRequest& r) { return getLog(r); });
    m_http.route(QStringLiteral("/log"), Method::Put, [this](const QHttpServerRequest& r) { return putLog(r); });
}

bool Server::start(QString* error) {
    QDir().mkpath(m_opt.dataDir);
    if (!m_accounts.load(error) || !m_devices.load(error)) return false;

    // The server secret: random, made once, kept beside the data.
    const QString secretPath = QDir(m_opt.dataDir).filePath(QStringLiteral("server-secret"));
    const ReadResult s = readJson(secretPath);
    if (s.status == ReadStatus::Unreadable) {
        if (error) *error = QStringLiteral("%1 can't be read (%2)").arg(secretPath, s.error);
        return false;
    }
    QString hex = s.object.value(QStringLiteral("secret")).toString();
    if (!isHex(hex, 32)) {
        hex = randomHex(32);
        if (!writeJson(secretPath, QJsonObject{{QStringLiteral("secret"), hex}}, error)) return false;
    }
    m_secret = QByteArray::fromHex(hex.toLatin1());

    // Listen first, then hand the socket to Qt HTTP Server. bind(QTcpServer*)
    // works the same from Qt 6.4 (Ubuntu 24.04) to 6.11; listen() on the HTTP
    // server itself was removed in 6.8.
    m_tcp = new QTcpServer(this);
    if (!m_tcp->listen(m_opt.bind, m_opt.port)) {
        if (error)
            *error = QStringLiteral("can't listen on %1:%2 (%3) — is another copy running?")
                         .arg(m_opt.bind.toString()).arg(m_opt.port).arg(m_tcp->errorString());
        return false;
    }
    m_http.bind(m_tcp);
    return true;
}

quint16 Server::port() const { return m_tcp ? m_tcp->serverPort() : 0; }

// ---- who is asking ------------------------------------------------------------

QString Server::clientId(const QHttpServerRequest& req) {
    const QHostAddress peer = req.remoteAddress();
    const QByteArray xff = req.value("X-Forwarded-For");
    if (peer.isLoopback() && !xff.isEmpty()) {
        const QByteArray last = xff.split(',').constLast().trimmed();
        if (!last.isEmpty()) return QString::fromLatin1(last);
    }
    return peer.toString();
}

qint64 Server::brakeWait(const QString& client) {
    auto it = m_failures.find(client);
    if (it == m_failures.end()) return 0;
    const qint64 now = nowMs();
    QVector<qint64>& times = it.value();
    times.erase(std::remove_if(times.begin(), times.end(), [&](qint64 t) { return now - t > kBrakeWindowMs; }),
                times.end());
    if (times.isEmpty()) {
        m_failures.erase(it);
        return 0;
    }
    if (times.size() < kBrakeFailures) return 0;
    const qint64 wait = times.constLast() + kBrakeWaitMs - now;
    return wait > 0 ? wait : 0;
}

void Server::noteFailure(const QString& client) { m_failures[client].append(nowMs()); }

QHttpServerResponse Server::braked(qint64 waitMs) const {
    return fail(Status::TooManyRequests, "too_many",
                {{QStringLiteral("retryAfter"), static_cast<int>((waitMs + 999) / 1000)}});
}

QString Server::userOf(const QHttpServerRequest& req) const {
    QByteArray auth = req.value("Authorization").trimmed();
    if (!auth.toLower().startsWith("bearer ")) return {};
    const QString token = QString::fromLatin1(auth.mid(7).trimmed());
    auto it = m_sessions.find(token);
    if (it == m_sessions.end()) return {};
    if (nowMs() - it->lastUsed > kSessionIdleMs) {
        m_sessions.erase(it);
        return {};
    }
    it->lastUsed = nowMs();
    return it->user;
}

QString Server::newSession(const QString& user) {
    // Sweep idle sessions now and then so the table can't grow forever.
    const qint64 now = nowMs();
    for (auto it = m_sessions.begin(); it != m_sessions.end();)
        it = (now - it->lastUsed > kSessionIdleMs) ? m_sessions.erase(it) : std::next(it);
    const QString token = randomHex(32);
    m_sessions.insert(token, {user, now});
    return token;
}

QString Server::fakeSalt(const QString& user) const {
    const QByteArray mac = QMessageAuthenticationCode::hash(user.toUtf8(), m_secret, QCryptographicHash::Sha256);
    return QString::fromLatin1(mac.left(16).toHex());
}

// ---- routes ---------------------------------------------------------------------

QHttpServerResponse Server::version() const {
    QJsonObject out{{QStringLiteral("server"), QStringLiteral(IRONLOG_VERSION)}, {QStringLiteral("api"), 1}};
    // Optional: version.json beside the data names the newest APP release,
    // for an "update available" notice later.
    const ReadResult r = readJson(QDir(m_opt.dataDir).filePath(QStringLiteral("version.json")));
    if (r.status == ReadStatus::Ok)
        for (const char* key : {"latest", "url", "notes"})
            if (r.object.contains(QLatin1String(key))) out.insert(QLatin1String(key), r.object.value(QLatin1String(key)));
    return reply(out);
}

QHttpServerResponse Server::prelogin(const QHttpServerRequest& req) const {
    const QString user = Accounts::normalize(req.query().queryItemValue(QStringLiteral("user"), QUrl::FullyDecoded));
    const Account* a = m_accounts.find(user);
    // An unknown name gets an answer of exactly the same shape.
    return reply({
        {QStringLiteral("salt"), a ? a->salt : fakeSalt(user)},
        {QStringLiteral("kdf"), a ? a->kdf : QString::fromLatin1(kKdf)},
        {QStringLiteral("iterations"), a ? a->iterations : kIterations},
    });
}

QHttpServerResponse Server::registerAccount(const QHttpServerRequest& req) {
    const QString client = clientId(req);
    if (const qint64 wait = brakeWait(client)) return braked(wait);
    QJsonObject in;
    if (!bodyObject(req, in)) return fail(Status::BadRequest, "bad_json");

    // A wrong invite counts as a failure: guessing invites is guessing passwords.
    if (!m_opt.invite.isEmpty() && str(in, "invite").trimmed().compare(m_opt.invite, Qt::CaseInsensitive) != 0) {
        noteFailure(client);
        return fail(Status::Forbidden, "bad_invite");
    }
    const QString user = Accounts::normalize(str(in, "username"));
    const QString salt = str(in, "salt"), kdf = str(in, "kdf"), key = str(in, "loginKey");
    const int iterations = in.value(QStringLiteral("iterations")).toInt();
    if (!Accounts::validName(user)) return fail(Status::BadRequest, "bad_username");
    if (!isHex(salt, 16) || !isHex(key, 32) || kdf != QLatin1String(kKdf) || iterations < kMinIterations
        || iterations > kMaxIterations)
        return fail(Status::BadRequest, "bad_key");

    switch (m_accounts.add(user, salt, kdf, iterations, key)) {
    case Accounts::AddResult::Taken:
        return fail(Status::Conflict, "username_taken");
    case Accounts::AddResult::Failed:
        return fail(Status::InternalServerError, "storage");
    case Accounts::AddResult::Ok:
        break;
    }
    clearFailures(client);
    const QString device = m_devices.remember(user, str(in, "device"));
    return reply({{QStringLiteral("token"), newSession(user)},
                  {QStringLiteral("username"), user},
                  {QStringLiteral("deviceToken"), device}});
}

QHttpServerResponse Server::login(const QHttpServerRequest& req) {
    const QString client = clientId(req);
    if (const qint64 wait = brakeWait(client)) return braked(wait);
    QJsonObject in;
    if (!bodyObject(req, in)) return fail(Status::BadRequest, "bad_json");
    const QString user = Accounts::normalize(str(in, "username"));
    if (!m_accounts.check(user, str(in, "loginKey"))) {
        noteFailure(client);
        // Never says WHICH part was wrong (UI spec AC-1).
        return fail(Status::Unauthorized, "bad_credentials");
    }
    clearFailures(client);
    const QString device = m_devices.remember(user, str(in, "device"));
    return reply({{QStringLiteral("token"), newSession(user)},
                  {QStringLiteral("username"), user},
                  {QStringLiteral("deviceToken"), device}});
}

QHttpServerResponse Server::session(const QHttpServerRequest& req) {
    const QString client = clientId(req);
    if (const qint64 wait = brakeWait(client)) return braked(wait);
    QJsonObject in;
    if (!bodyObject(req, in)) return fail(Status::BadRequest, "bad_json");
    const QString user = m_devices.userFor(str(in, "deviceToken"));
    if (user.isEmpty()) {
        noteFailure(client);
        return fail(Status::Unauthorized, "signed_out");   // revoked, or never existed
    }
    return reply({{QStringLiteral("token"), newSession(user)}, {QStringLiteral("username"), user}});
}

QHttpServerResponse Server::logout(const QHttpServerRequest& req) {
    QJsonObject in;
    if (!bodyObject(req, in)) return fail(Status::BadRequest, "bad_json");
    m_devices.forget(str(in, "deviceToken"));
    const QByteArray auth = req.value("Authorization").trimmed();
    if (auth.toLower().startsWith("bearer ")) m_sessions.remove(QString::fromLatin1(auth.mid(7).trimmed()));
    return reply({});   // the same answer whether or not the token existed
}

QHttpServerResponse Server::devices(const QHttpServerRequest& req) const {
    const QString user = userOf(req);
    if (user.isEmpty()) return fail(Status::Unauthorized, "auth");
    QJsonArray list;
    for (const Device& d : m_devices.of(user))
        list.append(QJsonObject{{QStringLiteral("id"), d.id()},
                                {QStringLiteral("label"), d.label},
                                {QStringLiteral("lastSeen"), d.lastSeen.toUTC().toString(Qt::ISODate)}});
    return reply({{QStringLiteral("devices"), list}});
}

QHttpServerResponse Server::revokeDevice(const QHttpServerRequest& req) {
    const QString user = userOf(req);
    if (user.isEmpty()) return fail(Status::Unauthorized, "auth");
    QJsonObject in;
    if (!bodyObject(req, in)) return fail(Status::BadRequest, "bad_json");
    if (!m_devices.forgetById(user, str(in, "id"))) return fail(Status::NotFound, "no_such_device");
    return reply({});
}

QHttpServerResponse Server::getLog(const QHttpServerRequest& req) const {
    const QString user = userOf(req);
    if (user.isEmpty()) return fail(Status::Unauthorized, "auth");
    const LogStore::Entry e = m_logs.get(user);
    if (!e.readable) return fail(Status::InternalServerError, "storage");
    // ?have=N: the app already holds revision N — skip sending the whole log.
    bool ok = false;
    const qint64 have = req.query().queryItemValue(QStringLiteral("have")).toLongLong(&ok);
    if (ok && have == e.revision) return reply({{QStringLiteral("revision"), e.revision}, {QStringLiteral("unchanged"), true}});
    return reply({{QStringLiteral("revision"), e.revision}, {QStringLiteral("data"), e.data}});
}

QHttpServerResponse Server::putLog(const QHttpServerRequest& req) {
    const QString user = userOf(req);
    if (user.isEmpty()) return fail(Status::Unauthorized, "auth");
    QJsonObject in;
    if (!bodyObject(req, in)) return fail(Status::BadRequest, "bad_json");
    const QJsonValue data = in.value(QStringLiteral("data"));
    if (!data.isString()) return fail(Status::BadRequest, "bad_data");
    if (data.toString().size() > kMaxLogChars) return fail(Status::PayloadTooLarge, "too_large");

    // Optimistic concurrency: the write must be based on what is stored NOW.
    // Otherwise 409 + the current revision; the app merges and tries again.
    const LogStore::Entry e = m_logs.get(user);
    if (!e.readable) return fail(Status::InternalServerError, "storage");
    const qint64 base = in.value(QStringLiteral("baseRevision")).toInteger(-1);
    if (base != e.revision) return fail(Status::Conflict, "conflict", {{QStringLiteral("revision"), e.revision}});

    const qint64 revision = m_logs.put(user, data.toString());
    if (revision < 0) return fail(Status::InternalServerError, "storage");
    return reply({{QStringLiteral("revision"), revision}});
}

} // namespace ironlog::server

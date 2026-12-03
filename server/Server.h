#pragma once
// Server — the IronLog sync server's HTTP API (arc42 §8.3, §8.8; ADR-016).
//
// Qt HTTP Server parses HTTP for us (TickTimer hand-wrote its parser and paid
// for it). Qt's docs say this module must not face the internet directly, so
// it binds 127.0.0.1 by default and Caddy is its only client: Caddy does TLS,
// limits request size, and forwards the caller's address in X-Forwarded-For.
//
//   GET  /version                      {server, api}           no sign-in
//   GET  /prelogin?user=…              {salt, kdf, iterations} no sign-in
//   POST /register  {invite, username, salt, kdf, iterations, loginKey, device}
//   POST /login     {username, loginKey, device}  → {token, deviceToken}
//   POST /session   {deviceToken}                 → {token, username}
//   POST /logout    {deviceToken}                 forget this device
//   GET  /devices                                 this account's devices
//   POST /devices/revoke {id}                     sign another device out
//   GET  /log?have=<rev>                          {revision, data | unchanged}
//   PUT  /log       {baseRevision, data}          {revision} or 409 {revision}
//
// "token" is a session token: in memory only, so a restart signs every app
// out of its SESSION — and each app quietly gets a new one with its device
// token. Persisting session tokens would be persisting open doors.

#include <QHash>
#include <QHostAddress>
#include <QHttpServer>
#include <QHttpServerRequest>
#include <QHttpServerResponse>
#include <QJsonObject>
#include <QObject>
#include <QVector>

#include "Accounts.h"
#include "Devices.h"
#include "LogStore.h"

class QTcpServer;

namespace ironlog::server {

class Server : public QObject {
    Q_OBJECT
public:
    struct Options {
        QString dataDir;
        QHostAddress bind = QHostAddress::LocalHost;   // NOT Any: Caddy is the only client
        quint16 port = 8081;                           // TickTimer has 8080 on the same box
        QString invite;                                // "" = anyone may join (LAN tests only)
    };

    explicit Server(Options options, QObject* parent = nullptr);

    // Loads the stores and listens. False + `error` if a file is damaged or
    // the port is taken: better not to start than to start wrong.
    bool start(QString* error);
    quint16 port() const;
    const Options& options() const { return m_opt; }
    int accountCount() const { return m_accounts.count(); }

    // The KDF the app must use for NEW accounts (ADR-033).
    static constexpr const char* kKdf = "pbkdf2-sha256";
    static constexpr int kIterations = 600000;      // OWASP's figure for PBKDF2-HMAC-SHA256
    static constexpr int kMinIterations = 100000;   // refuse weaker keys from a buggy client
    static constexpr int kMaxIterations = 10000000;
    static constexpr int kMaxLogChars = 20 * 1024 * 1024;   // Caddy also caps the body

    // The login brake: 3 failures within 15 minutes → wait 60 s after each
    // further failure (UI spec AC-1). Only FAILURES count, so a person who
    // signs in often is never slowed down.
    static constexpr int kBrakeFailures = 3;
    static constexpr qint64 kBrakeWindowMs = 15 * 60 * 1000;
    static constexpr qint64 kBrakeWaitMs = 60 * 1000;

private:
    QHttpServerResponse version() const;
    QHttpServerResponse prelogin(const QHttpServerRequest& req) const;
    QHttpServerResponse registerAccount(const QHttpServerRequest& req);
    QHttpServerResponse login(const QHttpServerRequest& req);
    QHttpServerResponse session(const QHttpServerRequest& req);
    QHttpServerResponse logout(const QHttpServerRequest& req);
    QHttpServerResponse devices(const QHttpServerRequest& req) const;
    QHttpServerResponse revokeDevice(const QHttpServerRequest& req);
    QHttpServerResponse getLog(const QHttpServerRequest& req) const;
    QHttpServerResponse putLog(const QHttpServerRequest& req);

    // Who signed in, from "Authorization: Bearer <token>" ("" = nobody).
    QString userOf(const QHttpServerRequest& req) const;
    QString newSession(const QString& user);

    // Who is asking, for the brake. Behind Caddy every request comes from
    // 127.0.0.1, so X-Forwarded-For is used — but ONLY from a loopback peer
    // (anyone else could forge it), and its LAST entry: the address Caddy
    // itself saw. (Since Caddy 2.5 it drops a client-supplied header anyway.)
    static QString clientId(const QHttpServerRequest& req);
    // 0 = may try; otherwise milliseconds left to wait.
    qint64 brakeWait(const QString& client);
    void noteFailure(const QString& client);
    void clearFailures(const QString& client) { m_failures.remove(client); }
    QHttpServerResponse braked(qint64 waitMs) const;

    // The salt a stranger gets for an unknown name: stable (same name → same
    // salt) and made from a server secret, so /prelogin doesn't reveal who
    // has an account.
    QString fakeSalt(const QString& user) const;

    Options m_opt;
    Accounts m_accounts;
    Devices m_devices;
    LogStore m_logs;
    QByteArray m_secret;
    QHttpServer m_http;
    QTcpServer* m_tcp = nullptr;

    struct Session {
        QString user;
        qint64 lastUsed = 0;
    };
    mutable QHash<QString, Session> m_sessions;     // token → who
    QHash<QString, QVector<qint64>> m_failures;     // client → failure times
};

} // namespace ironlog::server

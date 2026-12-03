#pragma once
// SyncClient — the WIRE: JSON requests to ironlog-server, one callback each.
//
// It knows HTTP and JSON, nothing about logs or merging (that's SyncService:
// wire below, policy above — the same split as TickTimer's SyncClient).
//
// Lessons pre-paid from TickTimer's TROUBLESHOOTING:
//   * Branch on the HTTP STATUS, not reply->error(): a 409 is an answer,
//     not a failure, but Qt reports it as an error too.
//   * status 0 means "no answer at all" (offline, DNS, TLS, timeout) — the
//     only case the app may call "Can't reach the server".
//   * Every request has a timeout. A phone on a bad network must not show
//     "Syncing…" forever.

#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QObject>
#include <functional>

namespace ironlog {

class SyncClient : public QObject {
    Q_OBJECT
public:
    struct Reply {
        int status = 0;          // HTTP status; 0 = the server never answered
        QJsonObject body;        // {} if the answer wasn't JSON (e.g. Caddy's 502 page)
        QString error() const { return body.value(QStringLiteral("error")).toString(); }
    };
    using Done = std::function<void(const Reply&)>;

    explicit SyncClient(QObject* parent = nullptr);

    void setServer(const QString& url) { m_server = url; }   // already normalised
    const QString& server() const { return m_server; }
    void setToken(const QString& token) { m_token = token; }  // session token ("" = none)

    void get(const QString& pathAndQuery, Done done);
    void post(const QString& path, const QJsonObject& body, Done done);
    void put(const QString& path, const QJsonObject& body, Done done);

    static constexpr int kTimeoutMs = 20000;

private:
    void send(const QByteArray& verb, const QString& path, const QJsonObject* body, Done done);
    QNetworkAccessManager m_net;
    QString m_server;
    QString m_token;
};

} // namespace ironlog

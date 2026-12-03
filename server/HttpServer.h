#pragma once
// HttpServer.h — the smallest HTTP/1.1 server that can sit behind Caddy.
//
// It is NOT a general web server and must never face the internet: it binds
// 127.0.0.1 and Caddy is its only client (ADR-016, rollout rule 3). Caddy has
// already parsed and cleaned every request, so this parser can be strict and
// short: one request per connection, Content-Length bodies only, hard limits
// on every size, a timeout on every connection. No files are served
// (rollout rule 4).

#include <QByteArray>
#include <QHash>
#include <QHostAddress>
#include <QJsonObject>
#include <QObject>
#include <QTcpServer>
#include <QUrlQuery>
#include <functional>

namespace ironlog::server {

struct Request {
    QByteArray method;                       // "GET", "PUT", …
    QString path;                            // "/log" (decoded, no query)
    QUrlQuery query;
    QHash<QByteArray, QByteArray> headers;   // names in lowercase
    QByteArray body;
    QString clientIp;                        // the real caller (from Caddy's X-Forwarded-For)

    QByteArray header(const QByteArray& lowerName) const { return headers.value(lowerName); }
    QString bearer() const;                  // the token of "Authorization: Bearer <token>"
};

struct Response {
    int status = 200;
    QByteArray body;                         // JSON unless contentType says otherwise
    QByteArray contentType = "application/json";
    QList<QPair<QByteArray, QByteArray>> headers;

    static Response json(int status, const QJsonObject& object);
    static Response error(int status, const QString& code, const QString& message = {});
    static Response empty(int status = 204);
};

class HttpServer : public QObject {
    Q_OBJECT
public:
    using Handler = std::function<Response(const Request&)>;

    static constexpr int kMaxHeaderBytes = 16 * 1024;
    static constexpr int kTimeoutMs = 20000;

    explicit HttpServer(Handler handler, QObject* parent = nullptr);

    // 32 MB by default: a log of many years is a few MB.
    void setMaxBodyBytes(qint64 n) { m_maxBody = n; }
    bool listen(const QHostAddress& address, quint16 port);
    quint16 port() const { return m_tcp.serverPort(); }
    QString errorString() const { return m_tcp.errorString(); }

private:
    void accept();
    Handler m_handler;
    QTcpServer m_tcp;
    qint64 m_maxBody = 32 * 1024 * 1024;
};

} // namespace ironlog::server

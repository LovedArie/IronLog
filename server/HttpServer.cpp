#include "HttpServer.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpSocket>
#include <QTimer>
#include <QUrl>

namespace ironlog::server {

namespace {

QByteArray reason(int status) {
    switch (status) {
    case 200: return "OK";
    case 201: return "Created";
    case 204: return "No Content";
    case 400: return "Bad Request";
    case 401: return "Unauthorized";
    case 403: return "Forbidden";
    case 404: return "Not Found";
    case 405: return "Method Not Allowed";
    case 408: return "Request Timeout";
    case 409: return "Conflict";
    case 411: return "Length Required";
    case 413: return "Content Too Large";
    case 429: return "Too Many Requests";
    case 431: return "Request Header Fields Too Large";
    default:  return status >= 500 ? "Internal Server Error" : "Error";
    }
}

void send(QTcpSocket* socket, const Response& r) {
    QByteArray out = "HTTP/1.1 " + QByteArray::number(r.status) + ' ' + reason(r.status) + "\r\n";
    // 204 has no body by definition; everything else says how long it is.
    if (r.status != 204) {
        out += "Content-Type: " + r.contentType + "\r\n";
        out += "Content-Length: " + QByteArray::number(r.body.size()) + "\r\n";
    }
    out += "Cache-Control: no-store\r\nConnection: close\r\n";
    for (const auto& h : r.headers) out += h.first + ": " + h.second + "\r\n";
    out += "\r\n";
    if (r.status != 204) out += r.body;
    socket->write(out);
    socket->disconnectFromHost();   // sends what is queued, then closes
}

// One connection = one request. Lives until the socket closes.
class Connection : public QObject {
public:
    Connection(QTcpSocket* socket, HttpServer::Handler* handler, qint64 maxBody, QObject* parent)
        : QObject(parent), m_socket(socket), m_handler(handler), m_maxBody(maxBody) {
        socket->setParent(this);
        connect(socket, &QTcpSocket::readyRead, this, &Connection::read);
        connect(socket, &QTcpSocket::disconnected, this, &QObject::deleteLater);
        QTimer::singleShot(HttpServer::kTimeoutMs, this, [this] {
            if (!m_done) fail(408, "timeout");
            else m_socket->abort();
        });
    }

private:
    void fail(int status, const char* code) {
        m_done = true;
        send(m_socket, Response::error(status, QString::fromLatin1(code)));
    }

    void read() {
        if (m_done) { m_socket->readAll(); return; }
        m_buffer += m_socket->readAll();

        if (m_headerEnd < 0) {
            m_headerEnd = m_buffer.indexOf("\r\n\r\n");
            if (m_headerEnd < 0) {
                if (m_buffer.size() > HttpServer::kMaxHeaderBytes) fail(431, "headers_too_large");
                return;
            }
            if (m_headerEnd > HttpServer::kMaxHeaderBytes) return fail(431, "headers_too_large");
            if (!parseHead(m_buffer.left(m_headerEnd))) return;   // parseHead answered
        }
        const qint64 have = m_buffer.size() - (m_headerEnd + 4);
        if (have < m_length) return;   // wait for the rest of the body

        m_request.body = m_buffer.mid(m_headerEnd + 4, m_length);
        m_done = true;
        send(m_socket, (*m_handler)(m_request));
    }

    bool parseHead(const QByteArray& head) {
        const QList<QByteArray> lines = head.split('\n');
        const QList<QByteArray> first = lines.value(0).trimmed().split(' ');
        if (first.size() != 3 || !first[2].startsWith("HTTP/1.")) { fail(400, "bad_request"); return false; }
        m_request.method = first[0];
        const QUrl url = QUrl::fromEncoded(first[1], QUrl::StrictMode);
        if (!url.isValid() || !first[1].startsWith('/')) { fail(400, "bad_request"); return false; }
        m_request.path = url.path();
        m_request.query = QUrlQuery(url);

        for (int i = 1; i < lines.size(); ++i) {
            const QByteArray line = lines[i].trimmed();
            const int colon = line.indexOf(':');
            if (colon <= 0) { fail(400, "bad_request"); return false; }
            m_request.headers.insert(line.left(colon).trimmed().toLower(), line.mid(colon + 1).trimmed());
        }
        // Chunked bodies are not supported: our clients always send a length.
        if (m_request.headers.contains("transfer-encoding")) { fail(411, "length_required"); return false; }
        if (m_request.headers.contains("content-length")) {
            bool ok = false;
            m_length = m_request.headers.value("content-length").toLongLong(&ok);
            if (!ok || m_length < 0) { fail(400, "bad_request"); return false; }
            if (m_length > m_maxBody) { fail(413, "too_large"); return false; }
        }

        // Who is really calling? Caddy (on loopback) appends the caller's
        // address as the LAST entry of X-Forwarded-For; earlier entries are
        // whatever the caller typed and are not trusted.
        const QHostAddress peer = m_socket->peerAddress();
        m_request.clientIp = peer.toString();
        if (peer.isLoopback()) {
            const QList<QByteArray> hops = m_request.headers.value("x-forwarded-for").split(',');
            const QByteArray last = hops.value(hops.size() - 1).trimmed();
            if (!last.isEmpty()) m_request.clientIp = QString::fromLatin1(last);
        }
        return true;
    }

    QTcpSocket* m_socket;
    HttpServer::Handler* m_handler;
    qint64 m_maxBody;
    QByteArray m_buffer;
    Request m_request;
    qint64 m_headerEnd = -1;
    qint64 m_length = 0;
    bool m_done = false;
};

} // namespace

QString Request::bearer() const {
    const QByteArray auth = header("authorization");
    return auth.startsWith("Bearer ") ? QString::fromLatin1(auth.mid(7).trimmed()) : QString();
}

Response Response::json(int status, const QJsonObject& object) {
    Response r;
    r.status = status;
    r.body = QJsonDocument(object).toJson(QJsonDocument::Compact);
    return r;
}

Response Response::error(int status, const QString& code, const QString& message) {
    QJsonObject o{{"error", code}};
    if (!message.isEmpty()) o.insert("message", message);
    return json(status, o);
}

Response Response::empty(int status) {
    Response r;
    r.status = status;
    return r;
}

HttpServer::HttpServer(Handler handler, QObject* parent) : QObject(parent), m_handler(std::move(handler)) {
    connect(&m_tcp, &QTcpServer::newConnection, this, &HttpServer::accept);
}

bool HttpServer::listen(const QHostAddress& address, quint16 port) { return m_tcp.listen(address, port); }

void HttpServer::accept() {
    while (QTcpSocket* socket = m_tcp.nextPendingConnection())
        new Connection(socket, &m_handler, m_maxBody, this);
}

} // namespace ironlog::server

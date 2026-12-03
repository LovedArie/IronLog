#include "services/SyncClient.h"

#include <QJsonDocument>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>

namespace ironlog {

SyncClient::SyncClient(QObject* parent) : QObject(parent) {}

void SyncClient::get(const QString& pathAndQuery, Done done) { send("GET", pathAndQuery, nullptr, std::move(done)); }
void SyncClient::post(const QString& path, const QJsonObject& body, Done done) { send("POST", path, &body, std::move(done)); }
void SyncClient::put(const QString& path, const QJsonObject& body, Done done) { send("PUT", path, &body, std::move(done)); }

void SyncClient::send(const QByteArray& verb, const QString& path, const QJsonObject* body, Done done) {
    QNetworkRequest req(QUrl(m_server + path));
    req.setTransferTimeout(kTimeoutMs);
    req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    req.setRawHeader("Accept", "application/json");
    if (!m_token.isEmpty()) req.setRawHeader("Authorization", "Bearer " + m_token.toLatin1());

    const QByteArray payload = body ? QJsonDocument(*body).toJson(QJsonDocument::Compact) : QByteArray();
    QNetworkReply* reply = m_net.sendCustomRequest(req, verb, payload);

    // `this` as the context: if the client is gone, the callback never runs.
    connect(reply, &QNetworkReply::finished, this, [reply, done = std::move(done)] {
        Reply r;
        r.status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();   // 0 if none
        const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        if (doc.isObject()) r.body = doc.object();
        reply->deleteLater();
        done(r);
    });
}

} // namespace ironlog

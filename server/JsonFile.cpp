#include "JsonFile.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QRandomGenerator>
#include <QSaveFile>

namespace ironlog::server {

ReadResult readJson(const QString& path) {
    ReadResult r;
    QFile f(path);
    if (!f.exists()) return r;                       // Missing: a fresh server
    if (!f.open(QIODevice::ReadOnly)) {
        r.status = ReadStatus::Unreadable;
        r.error = f.errorString();
        return r;
    }
    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        r.status = ReadStatus::Unreadable;
        r.error = err.error != QJsonParseError::NoError ? err.errorString() : QStringLiteral("not a JSON object");
        return r;
    }
    r.status = ReadStatus::Ok;
    r.object = doc.object();
    return r;
}

bool writeJson(const QString& path, const QJsonObject& object, QString* error) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly)) {
        if (error) *error = f.errorString();
        return false;
    }
    f.write(QJsonDocument(object).toJson(QJsonDocument::Indented));
    if (!f.commit()) {                               // the rename happens here
        if (error) *error = f.errorString();
        return false;
    }
    return true;
}

QString randomHex(int n) {
    QByteArray raw(n, Qt::Uninitialized);
    for (int i = 0; i < n; ++i)
        raw[i] = static_cast<char>(QRandomGenerator::system()->bounded(256));
    return QString::fromLatin1(raw.toHex());
}

bool isHex(const QString& s, int n) {
    if (s.size() != 2 * n) return false;
    for (const QChar c : s) {
        const bool digit = c >= QLatin1Char('0') && c <= QLatin1Char('9');
        const bool lower = c >= QLatin1Char('a') && c <= QLatin1Char('f');
        if (!digit && !lower) return false;
    }
    return true;
}

bool constantTimeEqual(const QByteArray& a, const QByteArray& b) {
    if (a.size() != b.size()) return false;
    unsigned char diff = 0;
    for (int i = 0; i < a.size(); ++i)
        diff |= static_cast<unsigned char>(a[i] ^ b[i]);
    return diff == 0;
}

} // namespace ironlog::server

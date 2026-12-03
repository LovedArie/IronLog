#include "Devices.h"

#include <QCryptographicHash>
#include <QJsonArray>
#include <QJsonObject>

#include "JsonFile.h"

namespace ironlog::server {

namespace {
// The label comes from the app and is shown on the Account screen: keep it
// one short line.
QString cleanLabel(QString label) {
    label = label.simplified();
    if (label.isEmpty()) label = QStringLiteral("A device");
    return label.left(40);
}
} // namespace

bool Devices::load(QString* error) {
    const ReadResult r = readJson(m_path);
    if (r.status == ReadStatus::Unreadable) {
        if (error) *error = QStringLiteral("%1 can't be read (%2)").arg(m_path, r.error);
        return false;
    }
    m_devices.clear();
    for (const QJsonValue v : r.object.value(QStringLiteral("devices")).toArray()) {
        const QJsonObject o = v.toObject();
        Device d;
        d.tokenHash = o.value(QStringLiteral("tokenHash")).toString();
        d.user = o.value(QStringLiteral("user")).toString();
        d.label = o.value(QStringLiteral("label")).toString();
        d.created = QDateTime::fromString(o.value(QStringLiteral("created")).toString(), Qt::ISODate);
        d.lastSeen = QDateTime::fromString(o.value(QStringLiteral("lastSeen")).toString(), Qt::ISODate);
        if (!d.tokenHash.isEmpty() && !d.user.isEmpty()) m_devices << d;
    }
    return true;
}

bool Devices::save() const {
    QJsonArray all;
    for (const Device& d : m_devices) {
        all.append(QJsonObject{
            {QStringLiteral("tokenHash"), d.tokenHash},
            {QStringLiteral("user"), d.user},
            {QStringLiteral("label"), d.label},
            {QStringLiteral("created"), d.created.toUTC().toString(Qt::ISODate)},
            {QStringLiteral("lastSeen"), d.lastSeen.toUTC().toString(Qt::ISODate)},
        });
    }
    return writeJson(m_path, QJsonObject{{QStringLiteral("version"), 1}, {QStringLiteral("devices"), all}});
}

QString Devices::hash(const QString& rawToken) {
    return QString::fromLatin1(QCryptographicHash::hash(rawToken.toLatin1(), QCryptographicHash::Sha256).toHex());
}

QString Devices::remember(const QString& user, const QString& label) {
    const QString raw = randomHex(32);
    Device d;
    d.tokenHash = hash(raw);
    d.user = user;
    d.label = cleanLabel(label);
    d.created = d.lastSeen = QDateTime::currentDateTimeUtc();
    m_devices << d;
    if (!save()) {
        m_devices.removeLast();
        return {};
    }
    return raw;
}

QString Devices::userFor(const QString& rawToken) {
    if (!isHex(rawToken, 32)) return {};
    const QByteArray h = hash(rawToken).toLatin1();
    for (Device& d : m_devices) {
        if (constantTimeEqual(d.tokenHash.toLatin1(), h)) {
            d.lastSeen = QDateTime::currentDateTimeUtc();
            save();   // best effort: "last seen" is a convenience, not a record
            return d.user;
        }
    }
    return {};
}

bool Devices::forget(const QString& rawToken) {
    const QString h = hash(rawToken);
    const auto before = m_devices.size();
    m_devices.removeIf([&](const Device& d) { return d.tokenHash == h; });
    return m_devices.size() != before && save();
}

bool Devices::forgetById(const QString& user, const QString& id) {
    if (id.size() != 12) return false;
    const auto before = m_devices.size();
    m_devices.removeIf([&](const Device& d) { return d.user == user && d.id() == id; });
    return m_devices.size() != before && save();
}

QList<Device> Devices::of(const QString& user) const {
    QList<Device> out;
    for (const Device& d : m_devices)
        if (d.user == user) out << d;
    return out;
}

} // namespace ironlog::server

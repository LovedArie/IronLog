#include "LogStore.h"

#include <QDir>
#include <QJsonObject>

#include "JsonFile.h"

namespace ironlog::server {

QString LogStore::pathOf(const QString& user) const {
    // `user` passed Accounts::validName(): no "/" and no leading ".", so this
    // can't point outside the logs folder.
    return QDir(m_dir).filePath(user + QStringLiteral(".json"));
}

LogStore::Entry LogStore::get(const QString& user) const {
    Entry e;
    const ReadResult r = readJson(pathOf(user));
    if (r.status == ReadStatus::Missing) return e;
    if (r.status == ReadStatus::Unreadable) {
        e.readable = false;
        return e;
    }
    e.revision = r.object.value(QStringLiteral("revision")).toInteger();
    e.data = r.object.value(QStringLiteral("data")).toString();
    e.updated = QDateTime::fromString(r.object.value(QStringLiteral("updated")).toString(), Qt::ISODate);
    return e;
}

qint64 LogStore::put(const QString& user, const QString& data) {
    const Entry old = get(user);
    if (!old.readable) return -1;   // never overwrite a damaged file
    const qint64 revision = old.revision + 1;
    const QJsonObject o{
        {QStringLiteral("revision"), revision},
        {QStringLiteral("updated"), QDateTime::currentDateTimeUtc().toString(Qt::ISODate)},
        {QStringLiteral("data"), data},
    };
    return writeJson(pathOf(user), o) ? revision : -1;
}

} // namespace ironlog::server

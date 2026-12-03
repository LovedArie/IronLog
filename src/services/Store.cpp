#include "services/Store.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

#include "services/LogJson.h"
#include "services/Persist.h"

namespace ironlog {

Store::LoadResult Store::load(const Catalog& catalog) const {
    LoadResult result;
    QFile file(m_path);
    if (!file.exists()) return result;   // NoFile: a first run
    if (!file.open(QIODevice::ReadOnly)) {
        result.status = LoadStatus::Unreadable;
        result.error = file.errorString();
        return result;
    }
    ParseResult parsed = logFromJson(file.readAll(), catalog);
    if (parsed.status != ParseResult::Status::Ok) {
        result.status = LoadStatus::Unreadable;
        result.error = parsed.error;
        return result;
    }
    result.status = LoadStatus::Ok;
    result.log = std::move(parsed.log);
    result.skippedItems = parsed.skippedItems;
    result.migratedFromV1 = parsed.migratedFromV1;
    return result;
}

bool Store::save(const Log& log, QString* error) const {
    QDir().mkpath(QFileInfo(m_path).absolutePath());
    QSaveFile file(m_path);
    if (!file.open(QIODevice::WriteOnly)) {
        if (error) *error = file.errorString();
        return false;
    }
    const QByteArray bytes = logToJson(log);
    if (file.write(bytes) != bytes.size() || !file.commit()) {
        // No commit → QSaveFile discards the temp file; the old log survives.
        if (error) *error = file.errorString();
        return false;
    }
    persist::flush();   // web: copy to the browser's storage (Persist.h)
    return true;
}

QString Store::moveAside() const {
    const QString target = m_path + ".unreadable-" + QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss");
    const bool ok = QFile::rename(m_path, target);
    persist::flush();
    return ok ? target : QString();
}

bool Store::keepV1Copy() const {
    const QFileInfo info(m_path);
    const QString target = info.absolutePath() + "/" + info.completeBaseName() + ".v1.json";
    if (QFile::exists(target)) return true;
    const bool ok = QFile::copy(m_path, target);
    persist::flush();
    return ok;
}

QString Store::keepCopy(const QString& tag) const {
    if (!QFile::exists(m_path)) return {};
    const QFileInfo info(m_path);
    const QString target = QStringLiteral("%1/%2.%3-%4.json").arg(info.absolutePath(), info.completeBaseName(), tag,
                                                                 QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss"));
    if (!QFile::copy(m_path, target)) return {};
    persist::flush();
    return target;
}

QString Store::backupDir() const { return QFileInfo(m_path).absolutePath() + "/backups"; }

bool Store::backupDaily(Date today) const {
    if (!QFile::exists(m_path)) return false;
    const QString dir = backupDir();
    QDir().mkpath(dir);
    const QString stem = QFileInfo(m_path).completeBaseName();
    const QString target = QStringLiteral("%1/%2-%3.json").arg(dir, stem, QString::fromStdString(today.toIso()));
    if (QFile::exists(target)) return true;
    if (!QFile::copy(m_path, target)) return false;
    const QList<Backup> all = backups();
    for (int i = kBackupsKept; i < all.size(); ++i) QFile::remove(all[i].path);
    persist::flush();
    return true;
}

QList<Store::Backup> Store::backups() const {
    QList<Backup> out;
    const QString stem = QFileInfo(m_path).completeBaseName();
    const QDir dir(backupDir());
    // Names end in an ISO date, so sorting by name backwards = newest first.
    const QFileInfoList files = dir.entryInfoList({stem + "-*.json"}, QDir::Files, QDir::Name | QDir::Reversed);
    for (const QFileInfo& f : files) {
        const auto date = Date::fromIso(f.completeBaseName().right(10).toStdString());
        if (date) out.append({f.absoluteFilePath(), *date, f.size()});
    }
    return out;
}

} // namespace ironlog

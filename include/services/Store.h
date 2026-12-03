#pragma once
// Store.h — the log file on disk (Pure Fabrication, ADR-005).
//   * atomic saves (QSaveFile, ADR-007): a crash mid-save keeps the old file
//   * an unreadable file is moved aside, never overwritten
//   * v1 files are migrated on load; the original is COPIED to ironlog.v1.json
//   * rotating daily backups, the last 7 (F4)

#include <QString>
#include <QStringList>

#include "core/Catalog.h"
#include "core/Records.h"

namespace ironlog {

class Store {
public:
    explicit Store(QString path) : m_path(std::move(path)) {}

    enum class LoadStatus { Ok, NoFile, Unreadable };
    struct LoadResult {
        LoadStatus status = LoadStatus::NoFile;
        Log log;
        int skippedItems = 0;
        bool migratedFromV1 = false;
        QString error;
    };
    LoadResult load(const Catalog& catalog) const;
    bool save(const Log& log, QString* error = nullptr) const;

    // Renames the file to "<name>.unreadable-<time>"; returns the new path ("" on failure).
    QString moveAside() const;
    // Copies the file to "<stem>.v1.json" once (never overwrites an existing copy).
    bool keepV1Copy() const;
    // Copies the file to "<stem>.<tag>-<time>.json" (before sync replaces the
    // log with another account's); returns the new path ("" = no file / failed).
    QString keepCopy(const QString& tag) const;

    static constexpr int kBackupsKept = 7;
    // Copies today's file to backups/ once per day and drops the oldest.
    bool backupDaily(Date today) const;
    struct Backup {
        QString path;
        Date date;
        qint64 bytes = 0;
    };
    QList<Backup> backups() const;   // newest first
    QString backupDir() const;

    const QString& path() const { return m_path; }

private:
    QString m_path;
};

} // namespace ironlog

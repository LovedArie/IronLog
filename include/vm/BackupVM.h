#pragma once
// BackupVM — backups and CSV export (UI spec AC-5, F4). QML singleton.
//   * the 7 daily backups: list, restore (undoable), back up now
//   * the CSV export: one zip with a CSV per record type; photos never leave

#include <QObject>
#include <QQmlEngine>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>

#include "services/Controller.h"

class BackupVM : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
public:
    explicit BackupVM(QObject* parent = nullptr);
    static BackupVM* create(QQmlEngine*, QJSEngine*);

    // Newest first: [{path, iso, label "Mon 23 · today", size "128 KB"}]
    Q_INVOKABLE QVariantList backups() const;
    Q_INVOKABLE QString backupFolder() const;
    // Copies the log as it is now into today's backup (replacing today's earlier copy).
    Q_INVOKABLE bool backupNow();
    // Replaces the log with a backup. Undoable. {ok, label, error}
    Q_INVOKABLE QVariantMap restore(const QString& path);

    // What the export holds: [{name "sets.csv", rows 212}]
    Q_INVOKABLE QVariantList exportContents() const;
    // The first lines of one file, to show what the format looks like.
    Q_INVOKABLE QString exportPreview(const QString& name, int lines = 4) const;
    Q_INVOKABLE QUrl defaultExportFolder() const;        // Documents
    Q_INVOKABLE QString exportFileName() const;          // "ironlog-2026-11-23.zip"
    // Writes the zip into the folder (a file URL or a path; empty = Documents). {ok, path, error}
    Q_INVOKABLE QVariantMap exportCsv(const QUrl& folder = {});
    Q_INVOKABLE void showInFolder(const QString& path) const;

signals:
    void backupsChanged();

private:
    ironlog::Controller* m_c;
};

#pragma once
// Controller.h — the ONE entry point for every change (GRASP Controller,
// ADR-006). View models never edit the log directly: they call change(),
// which applies the edit, saves atomically, makes it undoable, and emits
// logChanged() so every screen reloads.
//
// It also owns "now": core functions never read the clock (arc42 §8.12),
// so view models ask the controller for today() and pass it down. Tests and
// screenshots can pin the day with setToday().

#include <QObject>
#include <QString>
#include <QUndoStack>
#include <functional>

#include "core/Catalog.h"
#include "core/Records.h"
#include "services/Store.h"

namespace ironlog {

class Controller : public QObject {
    Q_OBJECT
public:
    // dataPath: the log file. dataDir: where exercises.json lives (":/data").
    explicit Controller(QString dataPath, QString dataDir = QStringLiteral(":/data"),
                        QString pictureIndex = {}, QObject* parent = nullptr);
    ~Controller() override;

    // The controller the view models use. Set by the constructor (last one wins).
    static Controller* instance();

    // Loads the catalog and the log. False only if the catalog can't be read.
    // An unreadable log is moved aside and the app starts empty (see notice()).
    bool open();

    const Log& log() const { return m_log; }
    const Catalog& catalog() const { return m_catalog; }
    Store& store() { return m_store; }
    const QString& dataDir() const { return m_dataDir; }

    // ---- time and ids (the only place that reads the clock) ----
    Date today() const;
    void setToday(Date d);            // pin the day (tests, screenshots)
    int minuteNow() const;            // minute of the day, 0..1439
    qint64 nowMs() const;
    Id newId() const;
    // Fills in id (if empty) and updatedAt. Use on every record you add or edit.
    template <typename T>
    T stamped(T record) const {
        if (record.id.empty()) record.id = newId();
        record.updatedAt = nowMs();
        return record;
    }

    // ---- the single write path ----
    // `what` names the change for Undo ("Delete set"). `edit` changes the log.
    void change(const QString& what, const std::function<void(Log&)>& edit);
    // Replace everything (restore a backup, load the demo). Undoable too.
    void replaceLog(const QString& what, Log log);
    // Same as change() but not on the undo stack (settings-like edits).
    void changeQuietly(const std::function<void(Log&)>& edit);
    // Every path above stamps what changed (sync::stampChanges, ADR-034):
    // changed records get a newer updatedAt, removed ones become tombstones.

    // A merge result from the sync service. Saved and shown, but NOT stamped,
    // not undoable and not an edit (edited() is not emitted).
    void applySynced(Log merged);

    QUndoStack* undoStack() { return &m_undo; }

    // What happened while opening, to show once ("Old file moved aside…"). "" = nothing.
    QString notice() const { return m_notice; }

signals:
    void logChanged();   // the log is different: screens reload
    void edited();       // ...because of a LOCAL edit: the sync service marks itself dirty
    void saveFailed(const QString& error);

private:
    friend class SnapshotCommand;
    Log asNewEdit(Log after) const;   // stampChanges(m_log, after, now)
    void applyEdit(Log log);          // apply + edited()
    void apply(Log log);              // set + save + logChanged()

    Store m_store;
    QString m_dataDir;
    QString m_pictureIndex;
    Catalog m_catalog;
    Log m_log;
    QUndoStack m_undo;
    QString m_notice;
    bool m_todayPinned = false;
    Date m_today;
};

} // namespace ironlog

#include "services/Controller.h"

#include <QDateTime>
#include <QUuid>

#include "core/SampleData.h"
#include "core/Sync.h"
#include "services/LogJson.h"

namespace ironlog {

namespace {
Controller* g_instance = nullptr;
}

// Undo by snapshot: the log is small (a few hundred KB at most), so keeping
// the "before" and "after" copies is simpler and safer than one inverse
// command per kind of edit.
//
// With sync (ADR-034) undo can no longer just PUT BACK the old copy: records
// another device added since would vanish, and an undone add would come back
// on the next sync because a missing record is not a delete. So undo and redo
// are NEW edits: only the records this change touched are set back, as
// tombstones or old values with fresh stamps (sync::revert + stampChanges).
class SnapshotCommand : public QUndoCommand {
public:
    SnapshotCommand(Controller* c, const QString& text, Log before, Log after)
        : QUndoCommand(text), m_c(c), m_before(std::move(before)), m_after(std::move(after)) {}
    void undo() override { m_c->applyEdit(m_c->asNewEdit(sync::revert(m_c->log(), m_after, m_before))); }
    void redo() override {
        if (m_first) {          // QUndoStack::push() calls redo() once: the change itself
            m_first = false;
            m_c->applyEdit(m_after);
            return;
        }
        m_c->applyEdit(m_c->asNewEdit(sync::revert(m_c->log(), m_before, m_after)));
    }

private:
    Controller* m_c;
    Log m_before, m_after;
    bool m_first = true;
};

Controller::Controller(QString dataPath, QString dataDir, QString pictureIndex, QObject* parent)
    : QObject(parent), m_store(std::move(dataPath)), m_dataDir(std::move(dataDir)),
      m_pictureIndex(std::move(pictureIndex)) {
    m_undo.setUndoLimit(50);
    g_instance = this;
}

Controller::~Controller() {
    if (g_instance == this) g_instance = nullptr;
}

Controller* Controller::instance() { return g_instance; }

bool Controller::open() {
    QString error;
    if (!loadCatalog(m_catalog, m_dataDir, m_pictureIndex, &error)) {
        m_notice = error;
        return false;
    }
    const Store::LoadResult loaded = m_store.load(m_catalog);
    switch (loaded.status) {
    case Store::LoadStatus::NoFile:
        m_log = Log{};
        m_log.profile = defaultProfile();
        break;
    case Store::LoadStatus::Unreadable: {
        const QString moved = m_store.moveAside();
        m_notice = QStringLiteral("The data file couldn't be read (%1). It was kept as %2 and a new log was started.")
                       .arg(loaded.error, moved.isEmpty() ? QStringLiteral("it is") : moved);
        m_log = Log{};
        m_log.profile = defaultProfile();
        break;
    }
    case Store::LoadStatus::Ok:
        m_log = loaded.log;
        if (loaded.migratedFromV1) {
            m_store.keepV1Copy();   // copy, never move (arc42 §8.2)
            m_log.profile = defaultProfile();
            m_log.profile.units = Unit::Kg;
            m_store.save(m_log);
            m_notice = QStringLiteral("Your log was updated to the new format. The old file was kept as a copy.");
        } else if (loaded.skippedItems > 0) {
            m_notice = QStringLiteral("%1 damaged entries were skipped while loading.").arg(loaded.skippedItems);
        }
        m_store.backupDaily(today());
        break;
    }
    m_undo.clear();
    emit logChanged();
    return true;
}

Date Controller::today() const {
    if (m_todayPinned) return m_today;
    const QDate d = QDate::currentDate();
    return Date{d.year(), d.month(), d.day()};
}

void Controller::setToday(Date d) {
    m_todayPinned = true;
    m_today = d;
}

int Controller::minuteNow() const {
    const QTime t = QTime::currentTime();
    return t.hour() * 60 + t.minute();
}

qint64 Controller::nowMs() const { return QDateTime::currentMSecsSinceEpoch(); }

Id Controller::newId() const { return QUuid::createUuid().toString(QUuid::WithoutBraces).toStdString(); }

void Controller::change(const QString& what, const std::function<void(Log&)>& edit) {
    Log after = m_log;
    edit(after);
    // push() calls redo() once, which applies + saves + signals.
    m_undo.push(new SnapshotCommand(this, what, m_log, asNewEdit(std::move(after))));
}

void Controller::replaceLog(const QString& what, Log log) {
    // "Make the log look like this one" (restore a backup, load sample data)
    // as a new edit, so the result also wins on every other device.
    m_undo.push(new SnapshotCommand(this, what, m_log, asNewEdit(sync::revert(m_log, m_log, log))));
}

void Controller::changeQuietly(const std::function<void(Log&)>& edit) {
    Log after = m_log;
    edit(after);
    applyEdit(asNewEdit(std::move(after)));
}

Log Controller::asNewEdit(Log after) const {
    return sync::stampChanges(m_log, std::move(after), nowMs(), [this] { return newId(); });
}

void Controller::applyEdit(Log log) {
    apply(std::move(log));
    emit edited();
}

void Controller::applySynced(Log merged) {
    // No stamping and no undo entry: every record already carries the stamp
    // of the device that wrote it. Not an edit, so edited() stays quiet.
    apply(std::move(merged));
}

void Controller::apply(Log log) {
    m_log = std::move(log);
    QString error;
    if (!m_store.save(m_log, &error)) emit saveFailed(error);
    emit logChanged();
}

} // namespace ironlog

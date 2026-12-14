#pragma once
// StretchVM — the daily stretch (F24, UI spec ST-1, ST-2). QML singleton.
//
// Two jobs:
//   1. Facts for the Today tab: routine(id), week(), coolDown().
//   2. The stretch player: start("morning") → begin() → … → save().
//      The player keeps END TIMES (G10), so a pause in the event loop or a
//      phone that slept never stretches a hold. Which steps a stretch has is
//      the pure core function stretching::stepsFor().

#include <QObject>
#include <QQmlEngine>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>
#include <vector>

#include "core/Stretching.h"
#include "services/Controller.h"

class StretchVM : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // ---- the player ----
    Q_PROPERTY(bool active READ active NOTIFY changed)              // a routine is open
    Q_PROPERTY(QString routineId READ routineId NOTIFY changed)     // morning | addons | cooldown
    Q_PROPERTY(QString title READ title NOTIFY changed)             // "Morning stretch"
    // ready | hold | switch | next | reps | done
    Q_PROPERTY(QString phase READ phase NOTIFY changed)
    Q_PROPERTY(bool paused READ paused NOTIFY changed)
    Q_PROPERTY(int index READ index NOTIFY changed)                 // 0-based stretch
    Q_PROPERTY(int count READ count NOTIFY changed)
    Q_PROPERTY(int doneCount READ doneCount NOTIFY changed)
    // {id, name, area, how, tight, reps, picture, sides:[…], cue}
    Q_PROPERTY(QVariantMap stretch READ stretch NOTIFY changed)
    Q_PROPERTY(QString nextName READ nextName NOTIFY changed)       // "" on the last one
    Q_PROPERTY(int side READ side NOTIFY changed)                   // 0-based
    Q_PROPERTY(int sideCount READ sideCount NOTIFY changed)
    Q_PROPERTY(QString sideLabel READ sideLabel NOTIFY changed)     // "Right side" / "Switch to Left side"
    Q_PROPERTY(int hold READ hold NOTIFY changed)                   // seconds per side, this stretch
    Q_PROPERTY(QString detail READ detail NOTIFY changed)           // "side 1 of 2 · hold 30 s · …"
    Q_PROPERTY(int remainingMs READ remainingMs NOTIFY ticked)
    Q_PROPERTY(double progress READ progress NOTIFY ticked)         // 1 → 0 as the phase runs out
    Q_PROPERTY(QString bigText READ bigText NOTIFY ticked)          // "0:28" or "5"
    // ---- done + reach test (ST-2) ----
    Q_PROPERTY(int minutes READ minutes NOTIFY changed)
    Q_PROPERTY(int xp READ xp NOTIFY changed)                       // Mobility XP, +2 a minute
    Q_PROPERTY(bool reachOffered READ reachOffered NOTIFY changed)  // morning routine, once a week
    Q_PROPERTY(int reachRight READ reachRight NOTIFY changed)
    Q_PROPERTY(int reachLeft READ reachLeft NOTIFY changed)
    Q_PROPERTY(int lastRight READ lastRight NOTIFY changed)         // -1 = never measured
    Q_PROPERTY(int lastLeft READ lastLeft NOTIFY changed)
    Q_PROPERTY(bool reachSkip READ reachSkip WRITE setReachSkip NOTIFY changed)
public:
    explicit StretchVM(QObject* parent = nullptr);
    static StretchVM* create(QQmlEngine*, QJSEngine*);

    // ---- facts for Today and other screens (mention App.rev in the binding) ----
    // {id, title, count, minutes, doneToday, names:[…], ids:[…]}; id: morning | addons | cooldown.
    Q_INVOKABLE QVariantMap routine(const QString& id) const;
    // The last 7 days ending today, for DayDots: [{letter, on, today}].
    Q_INVOKABLE QVariantList week() const;
    Q_INVOKABLE int morningsThisWeek() const;       // Monday–Sunday week
    // The cool-down picks after a session: [{id, name, area}] (P8).
    Q_INVOKABLE QVariantList coolDown() const;
    // Reach test history for the Progress chart: [{date, right, left}], oldest first.
    Q_INVOKABLE QVariantList reachHistory() const;
    Q_INVOKABLE int holdOf(const QString& stretchId) const;

    // ---- player actions ----
    Q_INVOKABLE bool start(const QString& routineId);   // false: unknown or empty routine
    Q_INVOKABLE void begin();                           // START on the first stretch
    Q_INVOKABLE void pause();
    Q_INVOKABLE void resume();
    Q_INVOKABLE QString adjust(int deltaSeconds);       // ±15 s; returns the snackbar text
    Q_INVOKABLE void skip();                            // doesn't count as done
    Q_INVOKABLE void doneReps();                        // DONE › on a rep-based stretch
    Q_INVOKABLE QString stop();                         // ✕; returns the snackbar text
    Q_INVOKABLE void setReach(const QString& side, int cm);   // "right" | "left", 0..40
    Q_INVOKABLE QString save();                         // SAVE on the done screen; returns the snackbar text

    bool active() const { return m_active; }
    QString routineId() const { return m_routine; }
    QString title() const { return m_title; }
    QString phase() const { return m_phase; }
    bool paused() const { return m_paused; }
    int index() const { return m_index; }
    int count() const { return static_cast<int>(m_ids.size()); }
    int doneCount() const { return static_cast<int>(m_done.size()); }
    QVariantMap stretch() const;
    QString nextName() const;
    Q_INVOKABLE QVariantList list() const;              // every stretch of the open routine: {name, area, done}
    int side() const;
    int sideCount() const;
    QString sideLabel() const;
    int hold() const;
    QString detail() const;
    int remainingMs() const;
    double progress() const;
    QString bigText() const;
    int minutes() const;
    int xp() const { return minutes() * 2; }
    bool reachOffered() const { return m_reachOffered; }
    int reachRight() const { return m_reachRight; }
    int reachLeft() const { return m_reachLeft; }
    int lastRight() const { return m_lastRight; }
    int lastLeft() const { return m_lastLeft; }
    bool reachSkip() const { return m_reachSkip; }
    void setReachSkip(bool skip);

signals:
    void changed();
    void ticked();
    void cue();        // a phase ended: the screen beeps and buzzes

private:
    const ironlog::Stretch* current() const;
    const ironlog::stretching::Step* step() const;
    void enterStretch(int index, bool first);
    void enterStep(int stepIndex);
    void advance(bool countIt);
    void finish();
    void tick();
    void reset();
    void writeEntry(bool withReach);
    std::vector<std::string> idsOf(const QString& routineId) const;

    ironlog::Controller* m_c;
    QTimer m_timer;
    bool m_active = false;
    QString m_routine, m_title, m_phase;
    bool m_paused = false;
    std::vector<std::string> m_ids;
    std::vector<std::string> m_done;
    int m_index = 0;
    std::vector<ironlog::stretching::Step> m_steps;
    int m_step = 0;
    qint64 m_endsAt = 0;       // ms; 0 = no timer running
    qint64 m_totalMs = 0;
    qint64 m_pausedLeft = 0;
    qint64 m_startedAt = 0, m_endedAt = 0;
    int m_startMinute = 0;
    bool m_reachOffered = false, m_reachSkip = false;
    int m_reachRight = 0, m_reachLeft = 0, m_lastRight = -1, m_lastLeft = -1;
};

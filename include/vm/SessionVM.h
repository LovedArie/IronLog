#pragma once
// SessionVM — the guided session (F9) and its review (F10). QML singleton.
//
// start(plan) creates the Session record and keeps the plan in memory; every
// set is saved through the Controller the moment it is logged, so nothing is
// lost if the screen is minimised. The "done" sets of an exercise are READ
// from the log (by session id), so Undo and deletes always show correctly.
//
// Timers store END TIMES (G10). One 250 ms QTimer here only moves `now`
// forward; it also ends holds and beeps when the rest is over, even while
// the session is minimised.

#include <QObject>
#include <QQmlEngine>
#include <QTimer>
#include <QVariantMap>
#include <vector>

#include "core/Review.h"
#include "services/Controller.h"

class SessionVM : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool active READ active NOTIFY changed)
    Q_PROPERTY(int rev READ rev NOTIFY changed)            // bumps on every state change
    Q_PROPERTY(qint64 now READ now NOTIFY ticked)          // ms; moves every 250 ms while active
    Q_PROPERTY(QString miniText READ miniText NOTIFY changed)   // "Box squat · set 1 of 3"
    Q_PROPERTY(QString sessionId READ sessionId NOTIFY changed)
public:
    explicit SessionVM(QObject* parent = nullptr);
    static SessionVM* create(QQmlEngine*, QJSEngine*);

    bool active() const { return m_active; }
    int rev() const { return m_rev; }
    qint64 now() const;
    QString miniText() const;
    QString sessionId() const { return QString::fromStdString(m_sessionId); }

    // Starts a session from a plan object (see the plan contract). False if
    // one is already running or the plan has no items.
    Q_INVOKABLE bool start(const QVariantMap& plan);

    // Everything the session screen shows:
    // {title, kind, index, count, setsLogged, setsTotal, startMs, isLast,
    //  restEndsMs, restTotalMs (0 = no rest shown),
    //  hold: {phase: idle|countdown|holding, endsAt, startedAt},
    //  item: {exerciseId, name, kind, sets, weight, unit, reps, seconds, why, cue, isNew, lastText,
    //         curWeight, curReps, curSeconds, curRir, curType, curNote, next (0-based set), allDone,
    //         done: [{id, weight, unit, reps, seconds, rir, type, note, pr}]},
    //  nextName}
    Q_INVOKABLE QVariantMap view() const;

    // ---- the open set ----
    Q_INVOKABLE void stepWeight(int direction);            // ±1: the next weight that exists in this place
    Q_INVOKABLE void setWeight(double weight);
    Q_INVOKABLE void setReps(int reps);
    Q_INVOKABLE void setHoldSeconds(int seconds);
    Q_INVOKABLE void setExtra(int rir, const QString& type, const QString& note);
    Q_INVOKABLE void logSet();                              // saves the set, starts the rest
    // ---- timed holds ----
    Q_INVOKABLE void holdStart();                           // 3-2-1, then the ring runs and logs itself
    Q_INVOKABLE void holdStop();                            // stop early and log what was held
    // ---- rest ----
    Q_INVOKABLE void restAdjust(int seconds);
    Q_INVOKABLE void restSkip();
    // ---- moving around ----
    Q_INVOKABLE void next();
    Q_INVOKABLE void prev();
    Q_INVOKABLE void goTo(int index);         // the session list of a wide window
    // ---- done sets ----
    Q_INVOKABLE void editSet(const QString& id, double weight, int reps, int seconds, int rir);
    Q_INVOKABLE void deleteSet(const QString& id);          // undoable (App.undo)
    // ---- the end ----
    // Sets the session's minutes and returns its id for the review.
    // With nothing logged the empty session is removed and "" is returned.
    Q_INVOKABLE QString finish();
    Q_INVOKABLE void discard();                             // removes the session and its sets (undoable)

    // ---- review (SS-5) ----
    // {sessionId, title, minutes, sets, prs, exercises: [{id, name}],
    //  overall, energy, joints, whyOverall, whyEnergy}
    Q_INVOKABLE QVariantMap reviewInfo(const QString& sessionId) const;
    Q_INVOKABLE void saveReview(const QString& sessionId, const QString& overall, const QString& energy,
                                const QString& joints, const QString& note);

signals:
    void changed();
    void ticked();
    void restOver();
    void holdOver();

private:
    struct Item {
        std::string exerciseId, name, kind, why, cue, lastText;
        ironlog::Unit unit = ironlog::Unit::Lb;
        int sets = 3, reps = 0, seconds = 0, rest = 0;
        double weight = 0.0;
        bool isNew = false;
        double curWeight = 0.0;
        int curReps = 0, curSeconds = 0;
    };
    std::vector<ironlog::StrengthSet> doneSets(const ironlog::Id& sessionId, const std::string& exerciseId) const;
    ironlog::review::Suggestion suggestionFor(const ironlog::Id& sessionId) const;
    void addSet(int reps, int seconds);
    void startRest();
    void bump();
    void tick();
    Item* current();
    const Item* current() const;

    ironlog::Controller* m_c;
    QTimer m_timer;
    int m_rev = 0;
    bool m_active = false;

    // The running session.
    ironlog::Id m_sessionId;
    QString m_title, m_kind, m_situation, m_place;
    std::vector<Item> m_items;
    int m_index = 0;
    qint64 m_startMs = 0;
    qint64 m_restEnds = 0, m_restTotal = 0;
    bool m_restBeeped = true;
    QString m_holdPhase = QStringLiteral("idle");
    qint64 m_holdEnds = 0, m_holdStarted = 0;
    int m_curRir = -1;
    QString m_curType = QStringLiteral("working"), m_curNote;

    // What the last finished session planned, for its review.
    ironlog::Id m_finishedId;
    std::vector<Item> m_finishedItems;
    bool m_finishedCramming = false;
};

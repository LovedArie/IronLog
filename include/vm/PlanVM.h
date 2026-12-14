#pragma once
// PlanVM — the Train now wizard's answers and the plan built from them
// (F7, F8 · UI spec TN-1 … TN-7). QML singleton.
//
// The answers live here, not in the screens, so ‹ Back keeps them and the
// next visit starts from last time. The plan is not saved: it is rebuilt
// from the log (planner::buildSession is pure), and a Swap changes only this
// copy until the session starts.
//
//     PlanVM.begin()                       // wizard opens: answers = last time
//     PlanVM.minutes = 30 …                // the taps
//     const plan = PlanVM.build()          // → the Plan object (see current())
//     SessionVM.start(plan)

#include <QObject>
#include <QQmlEngine>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

#include "core/Planner.h"
#include "services/Controller.h"

class PlanVM : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // The wizard's answers.
    Q_PROPERTY(int minutes READ minutes WRITE setMinutes NOTIFY answersChanged)
    Q_PROPERTY(QString situation READ situation WRITE setSituation NOTIFY answersChanged)   // normal | cramming | sore | sport | one
    Q_PROPERTY(QString place READ place WRITE setPlace NOTIFY answersChanged)               // home | gym | limited
    Q_PROPERTY(QStringList nearby READ nearby WRITE setNearby NOTIFY answersChanged)        // cramming, one
    Q_PROPERTY(QStringList sore READ sore WRITE setSore NOTIFY answersChanged)              // sore
    // Last time's answers (the outlined cards).
    Q_PROPERTY(int lastMinutes READ lastMinutes NOTIFY answersChanged)
    Q_PROPERTY(QString lastSituation READ lastSituation NOTIFY answersChanged)
    Q_PROPERTY(QString lastPlace READ lastPlace NOTIFY answersChanged)
    // Changes whenever the current plan does (build, swap). Mention it in bindings.
    Q_PROPERTY(int planRev READ planRev NOTIFY planChanged)
    Q_PROPERTY(bool hasPlan READ hasPlan NOTIFY planChanged)
public:
    explicit PlanVM(QObject* parent = nullptr);
    static PlanVM* create(QQmlEngine*, QJSEngine*);

    int minutes() const { return m_answers.minutes; }
    QString situation() const { return m_answers.situation; }
    QString place() const { return m_answers.place; }
    QStringList nearby() const { return m_answers.nearby; }
    QStringList sore() const { return m_answers.sore; }
    void setMinutes(int v);
    void setSituation(const QString& v);
    void setPlace(const QString& v);
    void setNearby(const QStringList& v);
    void setSore(const QStringList& v);
    int lastMinutes() const { return last().minutes; }
    QString lastSituation() const { return last().situation; }
    QString lastPlace() const { return last().place; }
    int planRev() const { return m_planRev; }
    bool hasPlan() const { return m_hasPlan; }

    // Wizard opens: the answers go back to last time's.
    Q_INVOKABLE void begin();
    // Tap a chip. "None" / "All over" clear the others, and the reverse.
    Q_INVOKABLE void toggleNearby(const QString& item);
    Q_INVOKABLE void toggleSore(const QString& part);

    // Profile facts the wizard shows.
    Q_INVOKABLE bool hasSport() const;
    Q_INVOKABLE QString sportName() const;                       // "Badminton"
    Q_INVOKABLE QString placeSummary(const QString& place) const; // "DB 5–25 lb, bands, treadmill"
    Q_INVOKABLE bool quietOnly() const;
    Q_INVOKABLE bool smallSpace() const;
    Q_INVOKABLE void setQuietOnly(bool on);
    Q_INVOKABLE void setSmallSpace(bool on);

    // Builds the plan from the answers, remembers the answers for next time.
    // Returns the Plan object:
    //   { title, kind, slot, minutes, mainMinutes, situation, place, nearby,
    //     warmup: {text, minutes}, stretchMinutes, cooldown: [string],
    //     notes: [string], limits, xp, items: [ { exerciseId, name, kind,
    //     pattern, sets, reps, seconds, weight, unit, restSeconds, why, cue,
    //     isNew, lastText, whyLines: [string], letter, canSwap } ] }
    Q_INVOKABLE QVariantMap build();
    // The plan on screen ({} if none). Read PlanVM.planRev in the binding.
    Q_INVOKABLE QVariantMap current() const;
    // Today card "Same as last time": builds from last time's answers.
    // null if there is no last time.
    Q_INVOKABLE QVariant sameAsLast();
    // "30 min · Normal · Home", or "" if there is no last time.
    Q_INVOKABLE QString lastSummary() const;

    // Swap sheet (TN-7): [{ id, name, reason }] — only what passes the safety filter.
    Q_INVOKABLE QVariantList swapOptions(int index) const;
    Q_INVOKABLE bool swap(int index, const QString& exerciseId);
    Q_INVOKABLE void undoSwap();

signals:
    void answersChanged();
    void planChanged();

private:
    struct Answers {
        int minutes = 30;
        QString situation = QStringLiteral("normal");
        QString place = QStringLiteral("home");
        QStringList nearby{QStringLiteral("Dumbbells"), QStringLiteral("Mat")};
        QStringList sore;
        bool known = false;      // false = defaults, nothing remembered yet
    };
    Answers last() const;
    void remember(const Answers& a);
    ironlog::planner::Context contextOf(const Answers& a) const;
    QVariantMap buildFrom(const Answers& a);
    QVariantMap toMap(const ironlog::planner::SessionPlan& plan) const;
    void setPlan(const ironlog::planner::SessionPlan& plan);

    ironlog::Controller* m_c;
    Answers m_answers;
    ironlog::planner::Context m_ctx;
    ironlog::planner::SessionPlan m_plan;
    ironlog::planner::SessionPlan m_beforeSwap;
    bool m_hasPlan = false;
    bool m_canUndoSwap = false;
    int m_planRev = 0;
};

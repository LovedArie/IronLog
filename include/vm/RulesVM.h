#pragma once
// RulesVM — offers, gates and goal tests for the screens (UI spec CP-1,
// CP-2; arc42 §8.19). QML singleton over rules::evaluate().
//
// Offers never act by themselves: only respond(id, true) changes anything.

#include <QObject>
#include <QQmlEngine>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

#include "core/Rules.h"
#include "services/Controller.h"

class RulesVM : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
public:
    explicit RulesVM(QObject* parent = nullptr);
    static RulesVM* create(QQmlEngine*, QJSEngine*);

    // ---- offers (CP-1) ----
    // The ONE offer Today may show, or {} when there is none:
    // {id, tests, over, title, text, accept, why:[…], source}
    Q_INVOKABLE QVariantMap currentOffer() const;
    // accepted = true: applies the offer's effects and remembers the yes.
    // accepted = false: "Not now", hidden for 7 days.
    // Returns the snackbar text. For the goal-tests card a yes changes
    // nothing here: the caller opens the GoalTests screen.
    Q_INVOKABLE QString respond(const QString& offerId, bool accepted);

    // ---- gates ----
    Q_INVOKABLE QVariantList gates() const;                 // [{id, title, text, kind, target, passed}]
    Q_INVOKABLE bool gatePassed(const QString& gateId) const;
    // Exercises whose gate isn't passed yet: the planner must leave them out.
    Q_INVOKABLE QStringList lockedExercises() const;

    // ---- goal tests (CP-2) ----
    Q_INVOKABLE int testsDueCount() const;
    // The tests to do now: the due ones, or every test that fits when none is
    // due ("Do them now"). [{id, name, skill, input, how, safety, unit,
    //  lowerIsBetter, maxSeconds, choices, later, passAtLeast, passText,
    //  sides:[{key, label, recordId, hasLast, last, lastText}]}]
    Q_INVOKABLE QVariantList testPlan() const;
    // "34 s", "8 cm", "Touching", "30+ min".
    Q_INVOKABLE QString valueText(const QString& testId, double value) const;
    // "+4 ↑ better" · "−1 ↓ worse" · "same" · "" when there is no earlier result.
    Q_INVOKABLE QString delta(const QString& recordId, double value) const;
    // results: [{recordId, value}]. Writes GoalTest records in one undoable
    // step. Returns the snackbar text.
    Q_INVOKABLE QString saveTests(const QVariantList& results);
    // For Progress → Body: [{date, label, value}] oldest first, and the next due day.
    Q_INVOKABLE QVariantList testHistory(const QString& recordId) const;
    Q_INVOKABLE QString nextTestsText() const;              // "Next tests: Mon 21 Dec" · "Goal tests are due"

private:
    ironlog::rules::Result result() const;
    struct Last { bool any = false; ironlog::Date date; double value = 0.0; };
    Last lastValue(const QString& recordId) const;
    const ironlog::rules::GoalTestDef* testOfRecord(const QString& recordId) const;

    ironlog::Controller* m_c = nullptr;
};

#pragma once
// ProgressVM — the Progress tab (UI spec PR-1…3): strength over time, weekly
// sets per muscle against the program's targets, body check-ins, the reach
// test and the goal tests. QML singleton. Numbers are in the user's unit.

#include <QObject>
#include <QQmlEngine>
#include <QVariantList>
#include <QVariantMap>

#include "services/Controller.h"

class ProgressVM : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
public:
    explicit ProgressVM(QObject* parent = nullptr);
    static ProgressVM* create(QQmlEngine*, QJSEngine*);

    // ---- strength (PR-1) ----
    // Newest first: [{setId, exerciseId, name, text "e1RM 45 lb" | "45 s", date "Sun 22 Nov", iso}]
    Q_INVOKABLE QVariantList recentPrs(int max = 5) const;
    // Exercises with at least one logged set, most trained first: [{id, name, timed, sets}]
    Q_INVOKABLE QVariantList trainedExercises() const;
    // {title, timed, unit, values: [..], labels: [first, last], count, changeText}
    Q_INVOKABLE QVariantMap series(const QString& exerciseId) const;
    // Sets this week per muscle against the program's target:
    // [{key, name, sets, text "7.5", low, high, target "10–20", status below|ok|above, fill 0..1}]
    // `all` = every muscle; otherwise only the ones trained or targeted this week.
    Q_INVOKABLE QVariantList muscleRows(bool all) const;
    Q_INVOKABLE QString programName() const;
    // {exerciseId: ""} when nothing stalled; else {exerciseId, name, sessions, text}
    Q_INVOKABLE QVariantMap stall() const;

    // ---- body (PR-2) ----
    // {due: bool, text "Due Sunday" | "Done Sun 22" | …, last "179 lb · 84.2 cm"}
    Q_INVOKABLE QVariantMap checkInStatus() const;
    // what: "weight" | "waist". {values, labels, unit, count, changeText "−3 lb in 6 weeks", trendText "−1 lb in 4 weeks"}
    Q_INVOKABLE QVariantMap bodySeries(const QString& what, int weeks = 6) const;
    // {values (left hand on top), labels, count, sides: [{name, text "17 cm", change "−2 cm"}]}
    Q_INVOKABLE QVariantMap reachSeries(int weeks = 8) const;
    // {dueText "next in 5 days" | "due now" | "not done yet", rows: [{title, text, date}]}
    Q_INVOKABLE QVariantMap goalTests() const;

    // ---- the weekly check-in sheet (PR-3) ----
    // {weight, waist, unit, weightStep, existing: bool, hint "Last week: …"} for a day.
    Q_INVOKABLE QVariantMap checkInDefaults(const QString& iso) const;
    // One check-in per day: saving again on the same day edits it. waist 0 = not given.
    Q_INVOKABLE bool saveCheckIn(const QString& iso, double weight, double waistCm);

private:
    ironlog::Controller* m_c;
};

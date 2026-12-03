#pragma once
// CoachVM — prehab blocks and the sport profile (F28, ADR-030; UI spec CP-5,
// CP-6). QML singleton. Every function is a fact about the log: mention
// App.rev in the binding so it re-runs.
//
//     property var block: { App.watch(App.rev); return CoachVM.prehab() }

#include <QObject>
#include <QQmlEngine>
#include <QVariantList>
#include <QVariantMap>

#include "core/Prehab.h"
#include "services/Controller.h"

class CoachVM : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
public:
    explicit CoachVM(QObject* parent = nullptr);
    static CoachVM* create(QQmlEngine*, QJSEngine*);

    // ---- prehab (CP-5) ----
    // {valid, show, id, title, reason, stage, minutes, done, target,
    //  header: "Knee stability · stage 1 · ~10 min · block 2 of 3 this week",
    //  meta:   "~10 min · 1 of 3 this week",
    //  items: [{exerciseId, name, kind, sets, reps, seconds, dose: "2 × 30 s", why}]}
    // valid: there is a block for this user. show: valid and the week's
    // blocks aren't all done yet (the Today row).
    Q_INVOKABLE QVariantMap prehab() const;
    // The block as a guided-session plan, for SessionVM.start(plan):
    // {kind: "prehab", title, header, minutes, situation: "normal", countsForQuest: false,
    //  items: [{exerciseId, name, kind, sets, reps, repsLow, repsHigh, seconds, weight: 0, unit, why}]}
    // Empty map when there is no block.
    Q_INVOKABLE QVariantMap prehabPlan() const;
    // Logs the block as done without the guided session (a Session of kind
    // "prehab"; never a quest session). Returns the snackbar text.
    Q_INVOKABLE QString logPrehabDone();

    // ---- sport (CP-6) ----
    // [{id, name}] — the sports that can be picked, then {id: "", name: "None"}.
    Q_INVOKABLE QVariantList sports() const;
    Q_INVOKABLE QString sportId() const;                   // "" = none
    Q_INVOKABLE void setSport(const QString& id);          // "" = none; applies at once
    // [{index (0 = Mon), label: "Mon", on}]
    Q_INVOKABLE QVariantList sportDays() const;
    Q_INVOKABLE void toggleSportDay(int index);
    // {id, name, written, days: "Sat",
    //  warmup: [{letter: "R", exerciseId, name, minutes}],
    //  weakSpots: [{spot, covers}], unwrittenText}
    // Empty map when no sport is picked.
    Q_INVOKABLE QVariantMap sportProfile() const;
    Q_INVOKABLE bool isSportDay(const QString& iso) const;

private:
    ironlog::prehab::Block block() const;
    int target() const;
    ironlog::Controller* m_c;
};

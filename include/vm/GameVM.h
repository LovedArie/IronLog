#pragma once
// GameVM — the game layer for QML (You tab, quest card, reveal). QML singleton.
//
// Everything it returns is DERIVED from the log on each call (ADR-014):
//
//     property var sheet: { App.watch(App.rev); return GameVM.sheet() }
//
// The only things it writes are the user's own choices: a pause, the weekly
// reward, the goal program, and the record of a rest token being spent.

#include <QImage>
#include <QObject>
#include <QQmlEngine>
#include <QVariantList>
#include <QVariantMap>

#include "services/Controller.h"

class GameVM : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(int maxTokens READ maxTokens CONSTANT)
    Q_PROPERTY(int rulesVersion READ rulesVersion CONSTANT)
public:
    explicit GameVM(QObject* parent = nullptr);

    int maxTokens() const;
    int rulesVersion() const;

    // ---- levels ----
    // {totalLevel, skills: [skill…]} in the fixed order Arms … Mobility.
    // skill = {name, level, xp, cost, progress 0..1, toNext, unit "sets"|"minutes",
    //          comeback, fading, fadesInDays (-1 = no warning), trained,
    //          lastDate (ISO or ""), daysSince (-1 = never), body (has a map area)}
    Q_INVOKABLE QVariantMap sheet() const;
    // Everything one skill got (arc42 §8.6.1): the skill map above plus
    //   week {sets|minutes, sessions|mornings, xp} · weeks [4 numbers] · weeksUnit
    //   body skills: muscles [{name, sets, low, high, status}], last {title, date, ago},
    //                lifts [{name, values, text, change}], holds [{name, text}],
    //                stretches "a · b", limits [{joint, side, stage, text}],
    //                joints [{joint, side, stage, lowered, redFlag, last, levels}],
    //                jointNames [..], recent [{date, title, text}]
    //   Stamina: entries [{title, date, text}], kinds [{name, minutes}], tests [{name, text}]
    //   Mobility: reach [{name, values, text}]
    Q_INVOKABLE QVariantMap skill(const QString& name) const;
    // The skill to warn about, or {} — {skill, days (until it fades; 0 = fading now), daysSince}.
    Q_INVOKABLE QVariantMap fadingNotice() const;

    // ---- body map ----
    // {areas: {Legs: {level, fading, shade 0..1}, …},
    //  pins: [{joint, side, skill, level, flagged, text, x, y}]}   x, y in the 1200 × 800 map
    Q_INVOKABLE QVariantMap bodyMap() const;
    // The skill under a point of the 1200 × 800 map, "" for none (uses the colour key).
    Q_INVOKABLE QString skillAt(int x, int y) const;

    // ---- weekly quest, streak, tokens ----
    // {items: [{title, kind, done}], done, total, complete, none, pauseReason, progress 0..1}
    Q_INVOKABLE QVariantMap quest() const;
    Q_INVOKABLE int streak() const;       // weeks
    Q_INVOKABLE int tokens() const;       // 0..maxTokens
    // Writes a RestTokenUse for every past week a token kept (not undoable,
    // does nothing when there is nothing to record). Call when a screen opens.
    Q_INVOKABLE void settleTokens();

    // ---- reward (ADR-022) ----
    Q_INVOKABLE QString reward() const;
    Q_INVOKABLE void setReward(const QString& text);

    // ---- pauses ----
    // {active, reason, label "Exams", start, end, days, daysLeft, questText}
    Q_INVOKABLE QVariantMap pause() const;
    Q_INVOKABLE int pauseCap(const QString& reason) const;
    Q_INVOKABLE QString pauseQuestText(const QString& reason) const;   // "Weekly target: 2 strength + 1 cardio."
    Q_INVOKABLE void startPause(const QString& reason, int days);
    Q_INVOKABLE void endPause();
    Q_INVOKABLE int crammingThisWeek() const;
    Q_INVOKABLE bool pauseOffer() const;          // 3 cramming sessions, no pause, not dismissed this week
    Q_INVOKABLE void dismissPauseOffer();

    // ---- XP of plans, sessions and days ----
    // plan: [{exerciseId | id, sets}] → "about +N XP".
    Q_INVOKABLE int previewXp(const QVariantList& plan) const;
    // {total, skills: [{skill, gained, levelBefore, levelAfter}], prs: [exercise names],
    //  questComplete, reward, tokenEarned}
    Q_INVOKABLE QVariantMap reveal(const QString& sessionId) const;
    Q_INVOKABLE int sessionXp(const QString& sessionId) const;
    Q_INVOKABLE int xpOn(const QString& iso) const;                // everything earned that day
    Q_INVOKABLE int mobilityXp(int minutes) const;

    // ---- You tab (game off too) ----
    // 7 × weeks cells, oldest Monday first: {date, level 0..3, future}
    Q_INVOKABLE QVariantList heat(int weeks = 12) const;
    // [{id, name, reason}] — exercises the body stage opened that were never logged.
    Q_INVOKABLE QVariantList unlocks() const;
    // {goal: {id, name, sub}, cardio: {title, sub}, sport: {title, sub},
    //  prehab: {show, title, sub}, limits: {sub}}
    Q_INVOKABLE QVariantMap programsCard() const;
    Q_INVOKABLE QVariantList programs() const;                     // [{id, name, blurb, week, current}]
    Q_INVOKABLE void setProgram(const QString& id);

    // True once after the balance table changed ("Game rules updated — levels recalculated").
    Q_INVOKABLE bool rulesChanged();

private:
    QVariantMap skillMap(int index) const;
    ironlog::Controller* m_c;
    mutable QImage m_key;
};

#pragma once
// Game.h — levels and rewards (arc42 §8.6, ADR-014, ADR-022, ADR-039).
//
// Nothing here is stored. XP, levels, decay, the quest, tokens and the
// streak are worked out from the log every time, so two devices always
// agree and rebalancing the game is a change to ONE table (Balance).
// Pure functions; "today" is always a parameter.

#include <array>
#include <string>
#include <utility>
#include <vector>

#include "core/Catalog.h"
#include "core/Program.h"
#include "core/Records.h"

namespace ironlog::game {

// The balance table. Change a number → bump `version`; the app then says
// "Game rules updated — levels recalculated" once.
struct Balance {
    int version = 3;            // 3: logarithmic level curve (ADR-039)
    int xpSet = 10;             // a strength or timed set → its main skill
    int xpHelper = 5;           // … and each other skill it helps (half-set rule)
    int xpPr = 25;              // a personal record → main skill
    int xpZone2PerMin = 2;      // easy cardio
    int xpHardPerMin = 3;       // intervals, hard cardio, badminton
    int xpMobilityPerMin = 2;   // stretching
    int xpGoalTest = 10;
    int levelCost = 50;         // level 1 → 2 costs this much …
    double levelGrowth = 1.2;   // … and each level 20 % more than the last (ADR-039)
    int graceDays = 14;         // days without XP before a skill starts to fade
    double decayPerDay = 0.005; // −0.5 % of the skill's XP per day
    int warnDays = 3;           // "starts fading in 3 days"
    double floorOfPeak = 0.5;   // never below 50 % of the skill's best
    int comebackFactor = 2;     // XP ×2 while below the best
    int maxTokens = 2;
};
const Balance& balance();

// Longest pause per reason, in days: exams 21 · sick 14 · injured 42 · travel 21.
int pauseCap(const std::string& reason);
// The last day a pause really protects (its end, cut at the reason's cap).
Date pauseEnd(const PausePeriod& p);
// The pause that covers `day` (caps applied), or nullptr.
const PausePeriod* pauseOn(const Log& log, Date day);
// Is decay stopped on this day? (a pause, or the game switched off — ADR-021)
bool frozenOn(const Log& log, Date day);

// The level curve is logarithmic: XP per set is flat, each level costs more.
// XP for level L → L+1: levelCost × levelGrowth^(L−1), rounded to a whole XP
// (50, 60, 72, 86, 104 …).
double costOfLevel(int level);
int levelForXp(double xp);
double xpForLevel(int level);      // XP needed to REACH this level (level 1 = 0): the costs below it, summed

struct SkillState {
    Skill skill = Skill::Arms;
    double xp = 0.0;               // today, after decay
    double peak = 0.0;             // the best it ever was
    int level = 1;
    double intoLevel = 0.0;        // XP inside the current level
    double levelCost = 50.0;       // XP this level needs
    int toNext = 0;                // sets (minutes for Stamina / Mobility) to the next level
    bool comeback = false;         // below the peak: XP counts double
    bool fading = false;           // losing XP right now
    int fadesInDays = -1;          // 1..warnDays = warning; -1 = no warning
    bool trained = false;
    Date lastXp;                   // last day it earned XP (valid when trained)
};

struct SkillSheet {
    std::array<SkillState, kSkillCount> skills;
    int totalLevel = 0;
    const SkillState& at(Skill s) const { return skills[static_cast<std::size_t>(s)]; }
};

SkillSheet computeSheet(const Log& log, const Catalog& catalog, Date today);

// What one session was worth, for the reveal after "How was it?".
struct SkillGain {
    Skill skill = Skill::Arms;
    int gained = 0;
    int levelBefore = 1;
    int levelAfter = 1;
};
struct SessionGain {
    int total = 0;
    std::vector<SkillGain> skills;      // only skills that gained, biggest first
    std::vector<std::string> prs;       // exercise ids with a personal record
};
SessionGain sessionGain(const Log& log, const Catalog& catalog, const Id& sessionId, Date today);
// XP earned from `from` to `to` (inclusive), in one skill or (skill = -1) in all.
int xpOnDays(const Log& log, const Catalog& catalog, Date from, Date to, Date today, int skill = -1);

// "About +N XP" for a plan: (exercise id, sets) pairs. No comeback bonus.
int previewXp(const Catalog& catalog, const std::vector<std::pair<std::string, int>>& items);

// ---- weekly quest, rest tokens, streak -------------------------------------

struct Quest {
    std::vector<program::WeekItem> items;
    int done = 0;
    bool complete = false;        // every item done (and there is at least one)
    bool none = false;            // sick / injured pause: no quest this week
    std::string pauseReason;      // "" = a normal week
};
// The quest of the Monday–Sunday week of `anyDay`. In a pause: exams → the
// exam-week minimum, travel → 1 session, sick / injured → no quest.
Quest weeklyQuest(const Program& p, const Log& log, Date anyDay);

struct Streak {
    int weeks = 0;                // consecutive weeks kept, up to now
    int tokens = 0;               // rest tokens in the bank (0..maxTokens)
    // Past weeks (their Mondays) a token kept that have no RestTokenUse
    // record yet: the app writes one for each, so the spend shows in the log.
    std::vector<Date> toSpend;
};
// A week is kept when its quest is complete, when it is paused, or when a
// rest token covers it (spent automatically, oldest first). Rest days never
// break it; a set logged later for a past day restores that week. The
// running week counts once it is complete.
Streak streak(const Program& p, const Log& log, Date today);

} // namespace ironlog::game

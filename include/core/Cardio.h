#pragma once
// Cardio.h — the cardio program (arc42 §8.20, ADR-029, F27).
//
// A 10-minute talk test gives the easy pace (speed + incline). The weekly
// table is built from it: 2 weeks per step, and every step changes ONE
// thing (P10): +5 min until 40 min, then speed and incline take turns.
// A walk is 5 min easy → the main block → 5 min easy.
//
// Pure functions. Speeds are km/h inside (the UI shows mph or km/h).
// "today" and elapsed time are always parameters.

#include <string>
#include <vector>

#include "core/Body.h"
#include "core/Records.h"

namespace ironlog::cardio {

constexpr double kMphToKmh = 1.609344;
constexpr int kStartMinutes = 25;
constexpr int kMaxMinutes = 40;
constexpr int kStepWeeks = 2;              // weeks per step
constexpr int kEasyMinutes = 5;            // before and after the main block
constexpr double kSpeedStep = 0.2 * kMphToKmh;        // one speed step
constexpr double kWarmupSlower = 0.5 * kMphToKmh;     // warm-up / cool-down pace
constexpr double kWarmupFlatter = 4.0;                // percent less incline
constexpr double kIntervalFaster = 0.5 * kMphToKmh;
constexpr int kIntervals = 6;              // 6 × (1 min faster + 2 min easy)
constexpr int kFeelWeeks = 2;              // "How was the pace?" is asked in weeks 1–2
constexpr int kIntervalsAfterWeek = 4;

// The talk-test result the program is built from. Kept in Profile::kv:
//   cardio.speedKmh · cardio.incline · cardio.baseDate (week 1 starts here)
//   cardio.testDate (the last talk test; a redo moves this, not baseDate)
struct Base {
    bool valid = false;        // false = no talk test yet
    double speedKmh = 0.0;
    double incline = 0.0;
    Date start;                // week 1, day 1
    Date tested;               // last talk test
};
Base baseOf(const Profile& p);

enum class Change { Baseline, Minutes, Speed, Incline };

struct Step {
    int firstWeek = 1, lastWeek = 2;
    int minutes = kStartMinutes;   // the main block
    double speedKmh = 0.0;
    double incline = 0.0;
    Change change = Change::Baseline;
};
// The first `count` steps of the table.
std::vector<Step> steps(const Base& base, int count);
// Week 1 on the base date, week 2 seven days later… 0 when there is no base.
int weekOf(const Base& base, Date today);
// The step a week belongs to (index into steps(); weeks < 1 give 0).
int stepIndexOf(int week);
Step stepFor(const Base& base, int week);

// "How was the pace?" (weeks 1–2) moves the next walk one speed step.
double adjustForFeel(double speedKmh, const std::string& feel);   // easy | right | hard
// The talk test: "Yes, harder" +1 step · "That's it" keep · "Too hard" −1 step.
double adjustForTalk(double speedKmh, const std::string& answer); // harder | right | hard
constexpr int kTalkMinutes = 10;
constexpr int kTalkQuestionEvery = 2;      // minutes
constexpr int kTalkQuestions = 5;

// ---- one walk --------------------------------------------------------------

struct Segment {
    std::string name;          // Warm-up | Main | Cool-down
    int minutes = 0;
    double speedKmh = 0.0;
    double incline = 0.0;
};
struct Walk {
    std::vector<Segment> parts;
    bool intervals = false;    // the first 18 min of Main: 6 × (1 fast + 2 easy)
    int totalMinutes() const;
};
Walk walkFor(const Step& step, bool intervals);

// Where a walk stands after `elapsedMs` of walking (pauses already taken out).
struct Where {
    int part = 0;              // index into Walk::parts; == parts.size() when the walk is over
    long long leftMs = 0;      // left in this part
    bool inInterval = false;   // inside the interval block
    bool fast = false;         // the fast minute
    int interval = 0;          // 1..6
    long long intervalLeftMs = 0;
    bool finished = false;
};
Where whereAt(const Walk& walk, long long elapsedMs);
// The planned pace at that point (the fast minute adds kIntervalFaster).
double speedAt(const Walk& walk, const Where& w);
double inclineAt(const Walk& walk, const Where& w);
// True when two points call for a beep between them (new part or new interval phase).
bool changed(const Where& a, const Where& b);

// Stamina XP per minute (§8.6): 2 for zone 2, 3 for intervals.
inline int xpPerMinute(bool intervals) { return intervals ? 3 : 2; }

// ---- what the program allows -----------------------------------------------

// Walks saved in the Monday–Sunday week of `anyDay` (treadmill / walk).
int walksInWeek(const Log& log, Date anyDay);
// True when this week's interval walk is still open (intervals accepted and
// no interval walk saved in the week).
bool intervalWalkDue(const Log& log, Date today);
// Jogging is impact: out while knee, ankle, hip or lower back is limited
// below stage 4, or any of them has a red flag.
bool impactBlocked(const body::State& s);
// Has any walk ever been saved? (the "don't hold the rails" tip shows until then)
bool anyWalkSaved(const Log& log);

} // namespace ironlog::cardio

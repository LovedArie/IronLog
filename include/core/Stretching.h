#pragma once
// Stretching.h — the daily stretch (arc42 §8.17, ADR-028, F24).
//
// Static holds live in the morning routine, the cool-down and the evening
// add-ons — never in a warm-up (P8). Everything here is a pure function of
// the log, the catalog and "today".

#include <array>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "core/Catalog.h"
#include "core/Records.h"

namespace ironlog::stretching {

constexpr int kDefaultHold = 30;     // seconds per side
constexpr int kMinHold = 15;
constexpr int kMaxHold = 60;         // tight spots work up to this
constexpr int kHoldStep = 15;
constexpr int kSwitchSeconds = 5;    // time to change sides
constexpr int kNextSeconds = 3;      // time to get into the next stretch
constexpr int kRepSeconds = 45;      // what a rep-based stretch counts as
constexpr int kCoolDownPicks = 4;

// A hold is 15–60 s in steps of 15.
int clampHold(int seconds);
// The hold for one stretch: the remembered value (Profile kv "hold.<id>"),
// else the routine's default (30 s).
int holdOf(const Profile& profile, const std::string& stretchId, int defaultHold = kDefaultHold);
std::string holdKey(const std::string& stretchId);

// What the player does for one stretch, in order.
enum class Phase { Hold, Switch, Reps };
struct Step {
    Phase phase = Phase::Hold;
    int seconds = 0;          // 0 for Reps: it waits for Done
    std::string label;        // "Right side", "Switch to Left side", "8–10 slow rounds"
    int side = 0;             // 0-based side this step belongs to
};
// Timed: Hold, (Switch, Hold)… one Hold per side. Rep-based: one Reps step.
std::vector<Step> stepsFor(const Stretch& s, int hold);

// How long one stretch / a list of stretches takes, switches and the 3 s
// "get into position" included.
int stretchSeconds(const Stretch& s, int hold);
int routineMinutes(const Catalog& catalog, const Profile& profile, const std::vector<std::string>& stretchIds);

// Did this entry do enough of its routine to count as "done"? Half the
// stretches or more (an entry without per-stretch holds counts as whole).
bool countsAsDone(const MobilityEntry& m, const Catalog& catalog);
// Was the routine done on that day?
bool doneOn(const Log& log, const Catalog& catalog, const std::string& routineId, Date day);
// The last 7 days ending today (index 6 = today): morning routine done?
std::array<bool, 7> lastSevenDays(const Log& log, const Catalog& catalog, Date today);

// Body areas stretched in the Monday–Sunday week of `anyDay`.
std::set<std::string> areasThisWeek(const Log& log, const Catalog& catalog, Date anyDay);
// The cool-down (P8): add-ons whose area has no stretch yet this week, up
// to 4. When the whole body is covered it falls back to the first add-ons.
std::vector<std::string> coolDownPicks(const Log& log, const Catalog& catalog, Date today);
// The stretch ids of a routine: "morning", "addons", or "cooldown" (picked).
std::vector<std::string> routineIds(const Log& log, const Catalog& catalog, const std::string& routineId, Date today);

// The weekly reach test: hand gap behind the back in cm, lower = better.
struct Reach {
    Date date;
    int right = 0;
    int left = 0;
};
// The newest measurement before `before` (both sides measured).
std::optional<Reach> lastReach(const Log& log, Date before);
// Due when the Monday–Sunday week of `today` has no measurement yet.
bool reachDue(const Log& log, Date today);
// All measurements, oldest first (for the Progress chart).
std::vector<Reach> reachHistory(const Log& log);

} // namespace ironlog::stretching

#pragma once
// Planner.h — what to do today (arc42 §8.5, ADR-013, ADR-031).
//
// buildSession() is a pure function: same inputs → same plan, and "today" is
// a parameter. The order inside is fixed and is the point of the design:
//   1. SAFETY FILTERS (equipment, every body limitation, red flags, pain
//      drops, quiet) — nothing later can put a filtered exercise back.
//   2. score what is left and pick the best per movement pattern; an
//      exercise already logged today is not planned a second time
//   3. fit the time budget (isolation goes first, the warm-up never)
//   4. set loads: double progression, one change at a time
// Every item carries its reasons, so the UI can answer "Why?".

#include <string>
#include <vector>

#include "core/Body.h"
#include "core/Catalog.h"
#include "core/Program.h"
#include "core/Records.h"

namespace ironlog::planner {

// The three answers of the Train now wizard.
struct Context {
    int minutes = 30;
    std::string situation = "normal";      // normal | cramming | sore | sport | one (just one exercise)
    std::string place = "home";            // home | gym | limited (normal, sore)
    std::vector<std::string> nearby;       // cramming, one: "Dumbbells", "Chair"… (empty = nothing)
    std::vector<std::string> sore;         // sore: "Legs", "Back"… or "All over"
    // "Before my sport": the sport's RAMP warm-up, read from data/sports/ by
    // the view model. Empty = ramp1 … ramp4.
    std::string sportName;                 // "Badminton"
    std::vector<std::string> sportWarmup;  // exercise ids
    // Exercises behind a "ready for…" gate that hasn't passed yet (ADR-027).
    // The rules engine names them; the planner never plans or offers them.
    std::vector<std::string> locked;
};

struct PlanItem {
    std::string exerciseId;
    std::string name;
    std::string kind;                  // reps | hold
    std::string pattern;
    int sets = 0;
    int reps = 0;                      // target per set (kind == reps)
    int seconds = 0;                   // target per set (kind == hold)
    double weight = 0.0;               // 0 = bodyweight
    Unit unit = Unit::Lb;
    int restSeconds = 60;
    std::string why;                   // one line under the exercise
    std::string cue;                   // "Pad your knee…", "Top weight: lower for 3 s"
    bool isNew = false;                // never logged before
    bool compound = false;
    std::vector<std::string> whyLines; // the Why? sheet: choice, load, safety
};

struct SessionPlan {
    std::string title;                 // "Strength B · home"
    std::string kind;                  // strength | recovery | warmup | single (one exercise)
    std::string slot;                  // "A" / "B" for strength, else ""
    int minutes = 0;                   // the whole session
    int warmupMinutes = 0;
    int mainMinutes = 0;
    int stretchMinutes = 0;
    std::string warmupText;
    std::string situation;
    std::string place;
    std::vector<std::string> notes;    // swaps with their reason, situation notes
    std::string limits;                // body::summary — "Knee (right) · stage 2"
    std::vector<PlanItem> items;
    std::vector<std::string> cooldown; // names of add-on stretches for areas not stretched this week (P8)
};

SessionPlan buildSession(const Profile& profile, const Context& ctx, const Log& log,
                         const Catalog& catalog, const Program& program,
                         const body::State& state, Date today);

// ---- pieces, also used by the view model and the tests ----

// Equipment names on hand: the place's kit, or the "nearby" chips when
// cramming or doing just one exercise.
std::vector<std::string> availableEquipment(const Profile& profile, const Context& ctx);
// Dumbbell weights (lb) on hand, ascending.
std::vector<double> availableDumbbells(const Profile& profile, const Context& ctx);
bool hasEquipment(const Exercise& e, const std::vector<std::string>& available);

// The whole safety filter: equipment, quiet / small space, body::fits.
// `reason` (optional) gets "your knee", "no bench here", "quiet only"…
bool allowed(const Exercise& e, const Profile& profile, const Context& ctx,
             const body::State& state, std::string* reason = nullptr);

// Allowed replacements for item `index`: same movement, same limits, not
// already in the plan. Best first. A one-exercise plan also offers the other
// movements, after the same-movement ones.
std::vector<std::string> swapOptions(const SessionPlan& plan, std::size_t index, const Profile& profile,
                                     const Context& ctx, const Catalog& catalog, const body::State& state);
// Replace item `index` (keeps the set count). False if the swap isn't allowed.
bool swap(SessionPlan& plan, std::size_t index, const std::string& exerciseId, const Profile& profile,
          const Context& ctx, const Log& log, const Catalog& catalog, const body::State& state, Date today);

// P9 return ramp: the share of normal sets today (0.6 in week 1, +0.1 a
// week, 1.0 = no ramp). Starts at profile.rampStart or after a pause > 3 weeks.
double rampFactor(const Profile& profile, const Log& log, Date today);
// Which week of the ramp today is in (1-based); 0 = no ramp.
int rampWeek(const Profile& profile, const Log& log, Date today);

// Minutes one item takes (~3 min per strength set incl. rest, P2).
double itemMinutes(const PlanItem& item);

// True if a sport day is today or tomorrow: no hard leg session (§8.21).
bool sportWithin24h(const Profile& profile, Date today);

} // namespace ironlog::planner

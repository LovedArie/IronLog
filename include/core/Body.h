#pragma once
// Body.h — what the body allows today (arc42 §8.18, ADR-026).
//
// A limitation is a joint, a side and a stage. Everything else here is
// DERIVED from the log (ADR-014): the stage in force today, red flags,
// exercises that are out after pain, the next-morning question, map pins.
// Pure functions; "today" is always a parameter.

#include <array>
#include <optional>
#include <string>
#include <vector>

#include "core/Catalog.h"
#include "core/Records.h"

namespace ironlog::body {

constexpr int kDropDays = 14;      // "down one stage for 2 weeks"
constexpr int kHoldDays = 7;       // "no increases for that joint this week"
constexpr int kPinDays = 7;        // pins show the last 7 days
constexpr int kMaxStage = 4;

// P7: pain during + the next morning → what to do.
//   0–3 and settled → Keep · 4–5 or still there → Hold · > 5 or worse → Drop
enum class PainAction { Keep, Hold, Drop };
PainAction painAction(int during, std::optional<int> nextMorning = std::nullopt);

// The highest joint stress (1 low · 2 medium · 3 high) a stage allows.
inline int maxStress(int stage) { return stage < 1 ? 1 : (stage > 3 ? 3 : stage); }

struct JointState {
    bool limited = false;          // a limitation is set (or a drop made one)
    Side side = Side::Both;
    int baseStage = kMaxStage;     // what the user set
    int stage = kMaxStage;         // in force today (base, minus an active drop)
    bool redFlag = false;          // out until "cleared by a professional"
    bool hold = false;             // no increases this week
    Date dropUntil;                // valid when stage < baseStage
};

struct DroppedExercise {
    std::string exerciseId;
    Date until;
    Joint joint = Joint::Knee;
};

struct State {
    std::array<JointState, kJointCount> joints;
    std::vector<DroppedExercise> dropped;

    const JointState& at(Joint j) const { return joints[static_cast<std::size_t>(j)]; }
    bool isDropped(const std::string& exerciseId) const;
    bool anyLimited() const;
};

State currentState(const Log& log, Date today);

// The safety filter (P3). It runs before any scoring and can't be overridden.
struct Fit {
    bool ok = true;
    Joint joint = Joint::Knee;     // the joint that says no (when !ok)
    bool redFlag = false;
    bool painDrop = false;         // out because of a pain report
    std::string reason() const;    // "your knee", "your shoulder (red flag)", "pain last time"
};
Fit fits(const Exercise& e, const State& s);

// The live limitation record of a joint, or nullptr.
const Limitation* limitationOf(const Log& log, Joint j);

// The report that still needs its "how is it this morning?" answer:
// a session or flare-up report from an earlier day with no next-morning
// report after it. Looks back 3 days.
std::optional<PainReport> pendingMorningCheck(const Log& log, Date today);

// Body-map pins: the latest report per joint from the last 7 days, if
// level >= 3 or flagged.
struct Pin {
    Joint joint = Joint::Knee;
    Side side = Side::Both;
    int level = 0;
    bool flagged = false;
};
std::vector<Pin> pins(const Log& log, Date today);

// The pain log of one joint, oldest first (deleted records left out).
std::vector<PainReport> painLog(const Log& log, Joint j);

// One line for plan screens: "Knee (right) · stage 2, Shoulder · stage 1" or "".
std::string summary(const Log& log, Date today);

} // namespace ironlog::body

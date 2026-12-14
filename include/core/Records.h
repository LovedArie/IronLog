#pragma once
// Records.h — the v2 domain model (arc42 §8.1, ADR-010).
//
// The log is a set of RECORDS. Every record has an id, an updatedAt stamp
// and a tombstone ("deleted"), so two devices can merge by record (ADR-015).
// v2 drops "one session per day": activities are records with a date + time.
//
// Pure C++17 — no Qt here. Nothing in core reads the clock: ids and
// timestamps are handed in by the services layer.

#include <map>
#include <string>
#include <vector>

#include "core/Date.h"

namespace ironlog {

using Id = std::string;

// What every record carries for sync.
struct Meta {
    Id id;
    long long updatedAt = 0;   // milliseconds since 1970 (UTC)
    bool deleted = false;      // tombstone: kept so a delete can be merged
};

// ---- small shared vocabularies -------------------------------------------

enum class Unit { Kg, Lb };
constexpr double kLbToKg = 0.45359237;   // exact (arc42 §8.7)
inline double toKg(double weight, Unit u) { return u == Unit::Kg ? weight : weight * kLbToKg; }
inline double fromKg(double kg, Unit u) { return u == Unit::Kg ? kg : kg / kLbToKg; }

enum class Joint { Knee, Shoulder, LowerBack, Ankle, Hip, Wrist, Neck };
constexpr int kJointCount = 7;
enum class Side { Left, Right, Both };

enum class Skill { Arms, Shoulders, Chest, Back, Core, Legs, Stamina, Mobility };
constexpr int kSkillCount = 8;

// Text forms used in JSON and on screen ("Lower back", "Right", "Legs").
const char* toString(Joint j);
const char* toString(Side s);
const char* toString(Skill s);
const char* toString(Unit u);                       // "kg" / "lb"
bool jointFromString(const std::string& s, Joint& out);
bool sideFromString(const std::string& s, Side& out);
bool skillFromString(const std::string& s, Skill& out);
bool unitFromString(const std::string& s, Unit& out);

// ---- records ---------------------------------------------------------------

// One training block: "Strength A", a walk, the morning stretch…
// Sets and cardio entries point at it with sessionId.
struct Session : Meta {
    Date date;
    int minute = 0;            // minute of the day it started (0..1439)
    std::string title;         // "Strength B · home"
    std::string kind;          // strength | cardio | stretch | prehab | warmup | recovery | sport | single
    int minutes = 0;           // how long it took
    std::string situation;     // normal | cramming | sore | sport | one
    std::string place;         // home | gym | limited
};

// A strength set OR a timed set (plank, wall sit): seconds > 0 means timed.
struct StrengthSet : Meta {
    Date date;
    int minute = 0;
    Id sessionId;
    std::string exerciseId;
    double weight = 0.0;       // as entered, in `unit` (0 = bodyweight)
    Unit unit = Unit::Lb;
    int reps = 0;
    int seconds = 0;
    int rir = -1;              // reps in reserve; -1 = not given
    std::string type = "working";   // working | warmup | drop | failure
    std::string note;

    bool timed() const { return seconds > 0; }
    double weightKg() const { return toKg(weight, unit); }
};

struct CardioEntry : Meta {
    Date date;
    int minute = 0;
    Id sessionId;
    std::string kind;          // treadmill | walk | run | bike | badminton | sport
    int minutes = 0;
    double speedKmh = 0.0;     // 0 = not given
    double incline = 0.0;      // percent
    std::string zone;          // zone2 | intervals | hard
    std::string feel;          // "" | easy | right | hard  (first 2 weeks, ADR-029)
};

struct MobilityEntry : Meta {
    Date date;
    int minute = 0;
    std::string routineId;     // morning | addons | cooldown
    int minutes = 0;
    std::map<std::string, int> holds;   // stretch id → seconds per side
    int reachRight = -1;       // towel-stretch hand gap in cm; -1 = not measured
    int reachLeft = -1;
};

struct BodyCheckIn : Meta {
    Date date;
    double bodyweight = 0.0;
    Unit unit = Unit::Lb;
    double waistCm = 0.0;      // 0 = not given
};

struct ProgressPhoto : Meta {
    Date date;
    std::string pose;          // front | side | back
    std::string fileRef;       // file name beside the log (never in exports)
    std::string previewRef;
    Id checkInId;
};

struct SessionReview : Meta {
    Date date;
    Id sessionId;
    std::string overall;       // great | good | ok | rough
    std::string energy;        // high | normal | low
    std::string joints;        // fine | twinge | pain
    std::string note;
    std::vector<std::string> prefilled;   // which answers the app suggested
};

struct GameModeChange : Meta {
    Date date;
    bool on = true;
};

struct PausePeriod : Meta {
    Date start;
    Date end;                  // inclusive
    std::string reason;        // exams | sick | injured | travel
};

struct RestTokenUse : Meta {
    Date week;                 // the Monday of the week it protected
};

struct UserReward : Meta {
    std::string text;
    Date since;
};

// A joint that needs care (ADR-026). Self-reported, never a diagnosis.
struct Limitation : Meta {
    Joint joint = Joint::Knee;
    Side side = Side::Both;
    int stage = 1;             // 1 (most careful) .. 4 (everything)
    Date since;
    std::string note;          // stays on the device
};

enum class PainKind { Session, FlareUp, NextMorning, WeeklyRating, RedFlagCleared };
const char* toString(PainKind k);
bool painKindFromString(const std::string& s, PainKind& out);

struct PainReport : Meta {
    Date date;
    int minute = 0;
    PainKind kind = PainKind::Session;
    Joint joint = Joint::Knee;
    Side side = Side::Both;
    int level = 0;             // 0..10
    std::string exerciseId;    // session reports only
    std::vector<std::string> flags;   // red flags: Swelling, Locking…
};

struct GoalTest : Meta {
    Date date;
    std::string testId;        // reach-right | balance-left | gassed | …
    double value = 0.0;
    std::string unit;          // cm | s | min | reps
};

struct TriggerResponse : Meta {
    Date date;
    std::string triggerId;
    bool accepted = false;
};

// ---- profile ---------------------------------------------------------------

struct Kit {
    std::vector<double> dumbbells;       // weights that exist, in lb
    std::vector<std::string> other;      // "Bands", "Mat", "Treadmill", "Bench"…
};

struct Profile {
    long long updatedAt = 0;
    bool onboarded = false;
    std::string goalProgram = "general";   // id of a file in data/programs/
    Unit units = Unit::Lb;
    std::vector<int> days;                 // usual training days, 0 = Monday
    std::map<std::string, Kit> equipment;  // home | gym | limited
    bool smallSpace = false;
    bool quietOnly = false;
    std::string sport;                     // id of data/sports/<id>.json, "" = none
    std::vector<int> sportDays;
    std::string lastTrained = "month";     // month | 1-3 | 3-12 | year | never
    Date rampStart;                        // P9: day the return ramp began (year 1970 = none)
    // Small per-feature state that doesn't deserve its own record type, e.g.
    // "hold.towel" = "45", "cardio.speedKmh" = "4.5". Synced with the profile.
    std::map<std::string, std::string> kv;
};

// Body weight can be weighed in another unit than the training weights
// (kg on the scale, lb on the dumbbells): kv "units.body", "" = the same.
inline Unit bodyUnit(const Profile& p) {
    Unit out = p.units;
    const auto it = p.kv.find("units.body");
    if (it != p.kv.end()) unitFromString(it->second, out);
    return out;
}

// ---- the log ---------------------------------------------------------------

struct Log {
    Profile profile;
    std::vector<Session> sessions;
    std::vector<StrengthSet> sets;
    std::vector<CardioEntry> cardio;
    std::vector<MobilityEntry> mobility;
    std::vector<BodyCheckIn> checkIns;
    std::vector<ProgressPhoto> photos;
    std::vector<SessionReview> reviews;
    std::vector<GameModeChange> gameModes;
    std::vector<PausePeriod> pauses;
    std::vector<RestTokenUse> tokenUses;
    std::vector<UserReward> rewards;
    std::vector<Limitation> limitations;
    std::vector<PainReport> pain;
    std::vector<GoalTest> goalTests;
    std::vector<TriggerResponse> triggers;
};

// Game mode = the last GameModeChange; no record yet = on.
bool gameOn(const Log& log);

// Find a live (not deleted) record by id; nullptr if none.
template <typename T>
const T* findById(const std::vector<T>& v, const Id& id) {
    for (const T& r : v)
        if (!r.deleted && r.id == id) return &r;
    return nullptr;
}
template <typename T>
T* findById(std::vector<T>& v, const Id& id) {
    for (T& r : v)
        if (!r.deleted && r.id == id) return &r;
    return nullptr;
}

// Compare two records by day then time — for sorting.
template <typename T>
bool earlier(const T& a, const T& b) {
    if (a.date != b.date) return a.date < b.date;
    return a.minute < b.minute;
}

} // namespace ironlog

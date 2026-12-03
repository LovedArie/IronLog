#pragma once
// Program.h — goal programs (F6): what a week should hold. Programs are
// DATA (data/programs/*.json), not code; the services layer loads them.

#include <map>
#include <string>
#include <vector>

#include "core/Records.h"
#include "core/Stats.h"

namespace ironlog {

struct PlannedSession {
    std::string kind;      // strength | cardio
    std::string title;     // "Strength" (the A/B letter is added per week) or "Zone 2 walk"
};

struct Program {
    std::string id;        // badminton | lean-upper | lean-lower | general
    std::string name;      // "Badminton singles"
    std::string blurb;     // one line for the picker
    std::vector<PlannedSession> week;                 // in the order they are usually done
    // Movement patterns per strength slot, in order (compound first):
    // "A" → squat, push, pull, core.  Slots take turns: A, B, A | B, A, B…
    std::vector<std::string> slotOrder;               // {"A", "B"}
    std::map<std::string, std::vector<std::string>> slotPatterns;   // not "slots": that word is a Qt macro
    stats::VolumeTarget defaultTarget;                // weekly sets per muscle
    std::map<std::string, stats::VolumeTarget> muscleTargets;   // by muscle display key
    int prehabPerWeek = 3;
    int examStrength = 2, examCardio = 1;             // the exam-week minimum (P5)

    stats::VolumeTarget targetFor(const std::string& muscleKey) const;
    int count(const std::string& kind) const;         // planned sessions of a kind per week
};

namespace program {

// The slot a strength session title names: "Strength B · home" → "B"; "" if none.
std::string slotOf(const std::string& sessionTitle);
// The slot the next strength session should use (they take turns).
std::string nextSlot(const Program& p, const Log& log, Date today);

struct WeekItem {
    std::string title;     // "Strength A", "Zone 2 walk"
    std::string kind;
    bool done = false;
};
// The planned sessions of the Monday–Sunday week of `anyDay`, with the ones
// already done ticked (a strength session ticks the first open strength
// item, and so on). Quick "cramming" sessions count as strength.
std::vector<WeekItem> weekStatus(const Program& p, const Log& log, Date anyDay);

// How many sessions of a kind were done in that week.
int doneInWeek(const Log& log, const std::string& kind, Date anyDay);

} // namespace program
} // namespace ironlog

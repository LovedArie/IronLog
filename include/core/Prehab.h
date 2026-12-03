#pragma once
// Prehab.h — sport profiles and prehab blocks (arc42 §8.21, ADR-030, F28).
//
// A prehab block is 10–12 minutes that keep a weak joint strong, a few
// times a week. Which block: from the user's limitations first, then the
// sport. The blocks and the sport profiles are DATA (data/prehab.json,
// data/sports/*.json); the services layer loads them into these structs.
// A block counts in the weekly plan, never in the quest.

#include <string>
#include <utility>
#include <vector>

#include "core/Body.h"
#include "core/Catalog.h"
#include "core/Records.h"

namespace ironlog {

struct SportProfile {
    std::string id;                       // badminton
    std::string name;                     // Badminton
    int order = 0;                        // place in the list of sports
    bool written = false;                 // false: only the name is known yet
    std::vector<std::string> areas;       // body areas it loads
    std::vector<std::string> warmup;      // RAMP exercise ids: raise, activate, mobilise, potentiate
    std::vector<std::pair<std::string, std::string>> weakSpots;   // spot → what covers it
};

namespace prehab {

struct Item {
    std::string exerciseId;
    int sets = 2;
    int reps = 0;                         // 0 for holds
    int seconds = 0;                      // 0 for reps
    std::string why;                      // "" = the catalog's line
};

// One block as written in the data file.
struct BlockDef {
    std::string id;                       // knee-1
    std::string title;                    // "Knee stability"
    std::string joint;                    // "Knee" — or "" for a sport block
    std::string sport;                    // "badminton" — or "" for a joint block
    int stage = 1;                        // the limitation stage it is written for
    int minutes = 10;
    std::vector<Item> items;
};

struct Data {
    int weeklyTarget = 3;
    std::vector<BlockDef> blocks;
};

// The block to do today. valid = false: nothing to show (no limitation
// that has a block and no sport block).
struct Block {
    bool valid = false;
    std::string id;
    std::string title;                    // "Knee stability · stage 1"
    std::string reason;                   // "For your knee" / "For badminton"
    int stage = 0;                        // 0 for a sport block
    int minutes = 0;
    int weeklyTarget = 3;
    std::vector<Item> items;
};

constexpr std::size_t kMinItems = 2;      // fewer left after the safety filter → no block

// Limitations first (in joint order), then the sport. For a joint the
// block with the highest stage not above the stage in force is used. Every
// exercise passes body::fits — the safety filter can't be overridden — and
// a joint with a red flag gets no block at all.
Block buildBlock(const body::State& state, const std::string& sport, const Catalog& catalog, const Data& data);

// Prehab sessions (Session.kind == "prehab") in the Monday–Sunday week.
int doneThisWeek(const Log& log, Date anyDay);

} // namespace prehab
} // namespace ironlog

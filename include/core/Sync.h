#pragma once
// Sync.h — combine two copies of a log (arc42 §8.3, ADR-015).
//
// A training log is append-mostly: two devices offline usually add
// DIFFERENT records. So the merge is a union by record id:
//   * a record on one side only          → kept
//   * the same id on both sides          → the newer updatedAt wins
//   * a tombstone is just a newer record → it beats an older edit, and an
//     edit newer than the tombstone wins the record back
//   * the profile                         → the newer one wins as a whole
// Pure function: no clock, no I/O. merge(a, b) and merge(b, a) give the same
// log, and merging the result again changes nothing.

#include <string>
#include <vector>

#include "core/Records.h"

namespace ironlog::sync {

// A record both sides changed in different ways (R3 step 5 — rare). The
// merge still picks a winner; this list lets the app tell the user.
struct Conflict {
    std::string type;   // "sets", "cardio", … or "profile"
    Id id;              // "" for the profile
};

struct MergeResult {
    Log log;
    std::vector<Conflict> conflicts;
    int fromRemote = 0;   // records the local copy did not have, or had older
};

// lastSyncedAt: updatedAt stamps above it are "changed since the last sync".
// With it (>= 0), a record changed on BOTH sides since then, differently, is
// reported as a conflict. Without it (-1) only true ties are reported: the
// same updatedAt with different content.
MergeResult merge(const Log& local, const Log& remote, long long lastSyncedAt = -1);

} // namespace ironlog::sync

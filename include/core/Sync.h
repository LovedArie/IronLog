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

#include <functional>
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
    int fromLocal = 0;    // records the REMOTE copy did not have, or had older:
                          // more than 0 means the server needs this result
};

// lastSyncedAt: updatedAt stamps above it are "changed since the last sync".
// With it (>= 0), a record changed on BOTH sides since then, differently, is
// reported as a conflict. Without it (-1) only true ties are reported: the
// same updatedAt with different content.
MergeResult merge(const Log& local, const Log& remote, long long lastSyncedAt = -1);

// ---- every local edit is a NEW edit (ADR-034) ------------------------------
//
// Merging by updatedAt only works if every changed record really gets a newer
// stamp, and a removed record leaves a tombstone. Those two promises are kept
// HERE, in one place, instead of in each of the ~50 view-model edits.

// Compares `after` with `before`, record by record (all fields but the stamp):
//   * a new or changed record      → updatedAt = a stamp newer than before's
//   * a record missing from after  → put back as a tombstone, stamped
//   * an unchanged record          → left exactly as it was
//   * a record without an id       → gets newId()
// "Newer" means max(nowMs, old updatedAt + 1): an edit wins even when this
// device's clock is behind the device that wrote the old version.
Log stampChanges(const Log& before, Log after, long long nowMs, const std::function<Id()>& newId);

// Undo, redo and "restore a backup" as new edits. For every record that
// differs between `from` and `to`, `current` gets the `to` version (a record
// `to` doesn't have becomes a tombstone). Records the change never touched —
// for example ones another device added since — stay as they are.
// Run stampChanges(current, result, …) on the result so the edits win.
//   undo    = revert(current, after,  before)
//   redo    = revert(current, before, after)
//   restore = revert(current, current, backup)
Log revert(const Log& current, const Log& from, const Log& to);

// ---- sample data ("Look around with sample data") ---------------------------
// Sample records have ids starting with "demo-" (SampleData.cpp). They are for
// looking around on one device and never go to a server.
bool hasDemo(const Log& log);
Log withoutDemo(Log log);

} // namespace ironlog::sync

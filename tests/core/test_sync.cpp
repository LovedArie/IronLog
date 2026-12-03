// test_sync.cpp — sync::merge (ADR-015, arc42 §8.3, quality scenario Q8).

#include "catch.hpp"

#include <algorithm>
#include <set>

#include "core/SampleData.h"
#include "core/Sync.h"

using namespace ironlog;

namespace {

const Date kDay{2026, 11, 23};

StrengthSet set(const char* id, long long updatedAt, int reps = 8, int minute = 0, Date d = kDay) {
    StrengthSet s;
    s.id = id; s.updatedAt = updatedAt; s.date = d; s.minute = minute;
    s.exerciseId = "dbbench"; s.weight = 20; s.reps = reps;
    return s;
}

std::vector<std::string> ids(const std::vector<StrengthSet>& v) {
    std::vector<std::string> out;
    for (const auto& s : v) out.push_back(s.id);
    return out;
}

StrengthSet find(const Log& log, const char* id) {
    for (const auto& s : log.sets)
        if (s.id == id) return s;
    FAIL("set not found: " << id);
    return {};
}

// The sets (and the profile's goal) are enough to tell two merged logs apart here.
bool sameSets(const Log& a, const Log& b) {
    if (a.sets.size() != b.sets.size()) return false;
    for (std::size_t i = 0; i < a.sets.size(); ++i) {
        const auto& x = a.sets[i]; const auto& y = b.sets[i];
        if (x.id != y.id || x.updatedAt != y.updatedAt || x.deleted != y.deleted || x.reps != y.reps) return false;
    }
    return a.profile.goalProgram == b.profile.goalProgram;
}

} // namespace

TEST_CASE("Sync: records on one side only are all kept (union)", "[sync]") {
    Log phone, pc;
    phone.sets = {set("a", 10), set("b", 11)};
    pc.sets = {set("c", 12)};
    const auto r = sync::merge(phone, pc);
    CHECK(r.log.sets.size() == 3);
    CHECK(r.fromRemote == 1);
    CHECK(r.conflicts.empty());
}

TEST_CASE("Sync: the same day logged on phone and PC offline keeps every set once (Q8)", "[sync]") {
    Log base;
    base.sets = {set("s1", 100, 8, 600), set("s2", 100, 8, 603)};
    Log phone = base, pc = base;
    phone.sets.push_back(set("p1", 200, 10, 606));
    phone.sets.push_back(set("p2", 201, 10, 609));
    pc.sets.push_back(set("c1", 150, 12, 700));

    const auto r = sync::merge(phone, pc);
    const auto got = ids(r.log.sets);
    CHECK(got == std::vector<std::string>{"s1", "s2", "p1", "p2", "c1"});        // by time
    CHECK(std::set<std::string>(got.begin(), got.end()).size() == got.size());   // each once
    CHECK(r.fromRemote == 1);
    CHECK(r.conflicts.empty());
    // The other device ends up with the same log.
    CHECK(sameSets(sync::merge(pc, phone).log, r.log));
}

TEST_CASE("Sync: the same id on both sides — the newer updatedAt wins", "[sync]") {
    Log a, b;
    a.sets = {set("x", 100, 8)};
    b.sets = {set("x", 200, 10)};
    CHECK(find(sync::merge(a, b).log, "x").reps == 10);
    CHECK(find(sync::merge(b, a).log, "x").reps == 10);
    CHECK(sync::merge(a, b).fromRemote == 1);
    CHECK(sync::merge(b, a).fromRemote == 0);
}

TEST_CASE("Sync: a tombstone beats an older edit", "[sync]") {
    Log a, b;
    a.sets = {set("x", 100, 9)};          // edited at 100
    b.sets = {set("x", 150)};
    b.sets[0].deleted = true;             // deleted at 150
    const auto r = sync::merge(a, b);
    REQUIRE(r.log.sets.size() == 1);      // the tombstone stays, so the delete can spread
    CHECK(r.log.sets[0].deleted);
    CHECK(sync::merge(b, a).log.sets[0].deleted);
}

TEST_CASE("Sync: an edit newer than the tombstone wins the record back", "[sync]") {
    Log a, b;
    a.sets = {set("x", 300, 11)};
    b.sets = {set("x", 150)};
    b.sets[0].deleted = true;
    CHECK_FALSE(find(sync::merge(a, b).log, "x").deleted);
    CHECK(find(sync::merge(b, a).log, "x").reps == 11);
}

TEST_CASE("Sync: an exact tie is settled the same way on both devices, and reported", "[sync]") {
    Log a, b;
    a.sets = {set("x", 100, 8)};
    b.sets = {set("x", 100, 12)};
    const auto ab = sync::merge(a, b), ba = sync::merge(b, a);
    CHECK(find(ab.log, "x").reps == find(ba.log, "x").reps);
    REQUIRE(ab.conflicts.size() == 1);
    CHECK(ab.conflicts[0].type == "sets");
    CHECK(ab.conflicts[0].id == "x");
    // On a tie between an edit and a delete, the delete wins.
    b.sets[0].deleted = true;
    CHECK(find(sync::merge(a, b).log, "x").deleted);
    CHECK(find(sync::merge(b, a).log, "x").deleted);
}

TEST_CASE("Sync: a record edited on both sides since the last sync is a conflict", "[sync]") {
    Log a, b;
    a.sets = {set("x", 210, 9), set("y", 220, 9), set("z", 50)};
    b.sets = {set("x", 230, 10), set("y", 90, 8), set("z", 50)};
    const auto r = sync::merge(a, b, 100);
    REQUIRE(r.conflicts.size() == 1);     // x: both after 100 · y: one side only · z: untouched
    CHECK(r.conflicts[0].id == "x");
    CHECK(find(r.log, "x").reps == 10);   // still merged: the newer edit
    CHECK(sync::merge(a, b).conflicts.empty());   // without a sync time only ties count
}

TEST_CASE("Sync: identical copies merge to themselves with nothing new", "[sync]") {
    const Log log = makeSampleLog(kDay);
    const auto r = sync::merge(log, log);
    CHECK(r.fromRemote == 0);
    CHECK(r.conflicts.empty());
    CHECK(r.log.sets.size() == log.sets.size());
    CHECK(r.log.cardio.size() == log.cardio.size());
    CHECK(r.log.pain.size() == log.pain.size());
    CHECK(r.log.limitations.size() == log.limitations.size());
    CHECK(r.log.profile.goalProgram == log.profile.goalProgram);
}

TEST_CASE("Sync: merging is commutative and idempotent", "[sync]") {
    Log a = makeSampleLog(kDay), b = a;
    a.sets.push_back(set("a-new", 5000000000000LL, 8, 30, kDay));
    a.sets[3].reps = 99; a.sets[3].updatedAt += 10;
    b.sets.push_back(set("b-new", 5000000000001LL, 9, 20, kDay));
    b.sets[5].deleted = true; b.sets[5].updatedAt += 20;
    b.cardio.pop_back();

    const Log ab = sync::merge(a, b).log, ba = sync::merge(b, a).log;
    CHECK(sameSets(ab, ba));
    CHECK(ab.cardio.size() == a.cardio.size());
    CHECK(ab.sets.size() == a.sets.size() + 1);
    // Again, with either input: nothing changes and nothing is "new".
    const auto again = sync::merge(ab, b);
    CHECK(sameSets(again.log, ab));
    CHECK(again.fromRemote == 0);
    CHECK(sameSets(sync::merge(ab, ab).log, ab));
    CHECK(sameSets(sync::merge(a, ab).log, ab));
}

TEST_CASE("Sync: record order is by day, then time, then id", "[sync]") {
    Log a, b;
    a.sets = {set("m", 1, 8, 30, kDay), set("z", 1, 8, 10, kDay)};
    b.sets = {set("b", 1, 8, 30, kDay), set("k", 1, 8, 0, kDay.addDays(-1))};
    CHECK(ids(sync::merge(a, b).log.sets) == std::vector<std::string>{"k", "z", "b", "m"});
    CHECK(ids(sync::merge(b, a).log.sets) == std::vector<std::string>{"k", "z", "b", "m"});
}

TEST_CASE("Sync: the newer profile wins as a whole", "[sync]") {
    Log a, b;
    a.profile.updatedAt = 100; a.profile.goalProgram = "general"; a.profile.units = Unit::Kg;
    b.profile.updatedAt = 200; b.profile.goalProgram = "badminton"; b.profile.units = Unit::Lb;
    for (const Log& m : {sync::merge(a, b).log, sync::merge(b, a).log}) {
        CHECK(m.profile.goalProgram == "badminton");
        CHECK(m.profile.units == Unit::Lb);   // not mixed field by field
        CHECK(m.profile.updatedAt == 200);
    }
    CHECK(sync::merge(a, b).conflicts.empty());
    REQUIRE(sync::merge(a, b, 50).conflicts.size() == 1);
    CHECK(sync::merge(a, b, 50).conflicts[0].type == "profile");
}

TEST_CASE("Sync: every record type is merged, not only sets", "[sync]") {
    Log a, b;
    Limitation knee; knee.id = "l"; knee.updatedAt = 1; knee.stage = 2;
    a.limitations = {knee};
    knee.stage = 1; knee.updatedAt = 2;
    b.limitations = {knee};
    PainReport p; p.id = "p"; p.date = kDay; p.level = 4;
    b.pain = {p};
    PausePeriod pause; pause.id = "pa"; pause.start = kDay; pause.end = kDay.addDays(3); pause.reason = "exams";
    a.pauses = {pause};
    GameModeChange g; g.id = "g"; g.date = kDay; g.on = false;
    b.gameModes = {g};
    const Log m = sync::merge(a, b).log;
    REQUIRE(m.limitations.size() == 1);
    CHECK(m.limitations[0].stage == 1);
    CHECK(m.pain.size() == 1);
    CHECK(m.pauses.size() == 1);
    CHECK_FALSE(gameOn(m));
}

// ---- what the server needs (fromLocal) ---------------------------------------

TEST_CASE("Sync: fromLocal counts what the other copy lacks; equal copies need nothing", "[sync]") {
    Log phone, server;
    phone.sets = {set("a", 10), set("b", 11)};
    server.sets = {set("a", 10)};
    CHECK(sync::merge(phone, server).fromLocal == 1);   // "b" must go up
    CHECK(sync::merge(phone, phone).fromLocal == 0);
    CHECK(sync::merge(phone, phone).fromRemote == 0);
}

// TickTimer ROLLOUT 2f: switching to a new, empty server looked like "the
// server moved, I'm not dirty → pull", and the pull REPLACED the planner with
// an empty one. Here a pull is always a merge, so the same situation uploads.
TEST_CASE("Sync: an empty new server never empties the device; everything goes up", "[sync][trap]") {
    Log phone;
    phone.sets = {set("a", 10), set("b", 11), set("c", 12)};
    phone.profile.goalProgram = "badminton";
    phone.profile.updatedAt = 5;
    const Log emptyServer;                       // revision 0, never heard of us
    const auto r = sync::merge(phone, emptyServer);
    CHECK(r.log.sets.size() == 3);
    CHECK(r.log.profile.goalProgram == "badminton");
    CHECK(r.fromRemote == 0);
    CHECK(r.fromLocal == 4);                     // 3 sets + the profile
}

// ---- every edit is a new edit (ADR-034) -------------------------------------

namespace {
Id counterId() {
    static int n = 0;
    return "new-" + std::to_string(++n);
}
} // namespace

TEST_CASE("Stamp: a changed record beats the old stamp even with a slow clock", "[sync][stamp]") {
    Log before;
    before.sets = {set("a", 1000, 8)};
    Log after = before;
    after.sets[0].reps = 10;
    const Log s = sync::stampChanges(before, after, /*now*/ 500, counterId);
    CHECK(find(s, "a").updatedAt == 1001);       // not 500: the clock is behind
    CHECK(find(s, "a").reps == 10);
}

TEST_CASE("Stamp: an unchanged record keeps its stamp; a new one gets an id and now", "[sync][stamp]") {
    Log before;
    before.sets = {set("a", 10)};
    Log after = before;
    StrengthSet fresh = set("", 0);
    after.sets.push_back(fresh);
    const Log s = sync::stampChanges(before, after, 9000, counterId);
    REQUIRE(s.sets.size() == 2);
    CHECK(find(s, "a").updatedAt == 10);
    CHECK_FALSE(s.sets[1].id.empty());
    CHECK(s.sets[1].updatedAt == 9000);
}

TEST_CASE("Stamp: a record erased from the vector comes back as a tombstone", "[sync][stamp]") {
    Log before;
    before.sets = {set("a", 10), set("b", 11)};
    Log after = before;
    after.sets.erase(after.sets.begin());        // a view model forgot to tombstone
    const Log s = sync::stampChanges(before, after, 9000, counterId);
    REQUIRE(s.sets.size() == 2);
    CHECK(find(s, "a").deleted);
    CHECK(find(s, "a").updatedAt == 9000);
    // …so the delete travels: the server's older live copy loses.
    Log server;
    server.sets = {set("a", 10), set("b", 11)};
    CHECK(find(sync::merge(s, server).log, "a").deleted);
}

TEST_CASE("Stamp: the profile gets a newer stamp only when it changed", "[sync][stamp]") {
    Log before;
    before.profile.updatedAt = 50;
    Log same = before;
    CHECK(sync::stampChanges(before, same, 9000, counterId).profile.updatedAt == 50);
    Log changed = before;
    changed.profile.goalProgram = "badminton";   // the default is "general"
    CHECK(sync::stampChanges(before, changed, 9000, counterId).profile.updatedAt == 9000);
}

TEST_CASE("Revert: undo an added set = a tombstone that also wins on the server", "[sync][undo]") {
    Log before;
    before.sets = {set("a", 10)};
    Log after = before;
    after.sets.push_back(set("x", 20));          // the change: add x
    // x syncs to the server; another device's set "y" arrives here.
    Log server = after;
    Log current = after;
    current.sets.push_back(set("y", 30));

    // Undo the change.
    const Log undone = sync::stampChanges(current, sync::revert(current, after, before), 40, counterId);
    CHECK(find(undone, "x").deleted);            // x is gone…
    CHECK_FALSE(find(undone, "y").deleted);      // …y was never part of the change
    CHECK_FALSE(find(undone, "a").deleted);

    // Next sync: the undo is not undone by the server's older copy of x.
    const auto r = sync::merge(undone, server);
    CHECK(find(r.log, "x").deleted);
    CHECK(r.fromLocal >= 1);
}

TEST_CASE("Revert: undo an edit restores the old value with a newer stamp; redo brings it back", "[sync][undo]") {
    Log before;
    before.sets = {set("a", 10, 8)};
    Log after = before;
    after.sets[0].reps = 12;
    after = sync::stampChanges(before, after, 20, counterId);

    const Log undone = sync::stampChanges(after, sync::revert(after, after, before), 30, counterId);
    CHECK(find(undone, "a").reps == 8);
    CHECK(find(undone, "a").updatedAt == 30);

    const Log redone = sync::stampChanges(undone, sync::revert(undone, before, after), 40, counterId);
    CHECK(find(redone, "a").reps == 12);
    CHECK(find(redone, "a").updatedAt == 40);
}

TEST_CASE("Revert: restoring a backup is a new edit that wins after sync", "[sync][undo]") {
    Log backup;
    backup.sets = {set("a", 10, 8)};
    Log current = backup;
    current.sets[0].reps = 3;                    // a bad edit…
    current.sets[0].updatedAt = 20;
    current.sets.push_back(set("b", 21));        // …and a set added after the backup
    const Log restored = sync::stampChanges(current, sync::revert(current, current, backup), 30, counterId);
    CHECK(find(restored, "a").reps == 8);
    CHECK(find(restored, "b").deleted);
    // The server still has the bad edit and b; the restore wins anyway.
    const auto r = sync::merge(restored, current);
    CHECK(find(r.log, "a").reps == 8);
    CHECK(find(r.log, "b").deleted);
}

TEST_CASE("Demo: sample records are found and stripped; real ones stay", "[sync][demo]") {
    Log log = makeSampleLog(kDay);
    CHECK(sync::hasDemo(log));
    log.sets.push_back(set("real-1", 10));
    const Log clean = sync::withoutDemo(log);
    CHECK_FALSE(sync::hasDemo(clean));
    REQUIRE(clean.sets.size() == 1);
    CHECK(clean.sets[0].id == "real-1");
    CHECK_FALSE(sync::hasDemo(Log{}));
}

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

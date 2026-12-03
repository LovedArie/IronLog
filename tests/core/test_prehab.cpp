// test_prehab.cpp — prehab blocks (arc42 §8.21, ADR-030). Pure C++.

#include "catch.hpp"

#include "core/Prehab.h"

using namespace ironlog;

namespace {

const Date kToday{2026, 11, 25};   // a Wednesday

Exercise ex(const char* id, Joint j = Joint::Knee, int stress = 0) {
    Exercise e;
    e.id = id; e.name = id;
    if (stress) e.stress[static_cast<std::size_t>(j)] = stress;
    return e;
}

Catalog catalog() {
    Catalog c;
    c.exercises = {ex("slbal", Joint::Knee, 1), ex("stepdown", Joint::Knee, 1), ex("sideplank", Joint::Shoulder, 1),
                   ex("birddog"), ex("rdl", Joint::Knee, 1), ex("splitsquat", Joint::Knee, 3), ex("deadbug")};
    return c;
}

prehab::Data data() {
    prehab::Data d;
    d.weeklyTarget = 3;
    d.blocks = {
        {"knee-1", "Knee stability", "Knee", "", 1, 10, {{"slbal", 2, 0, 30, ""}, {"stepdown", 2, 8, 0, ""}, {"sideplank", 2, 0, 20, ""}, {"birddog", 2, 8, 0, ""}}},
        {"knee-3", "Knee stability", "Knee", "", 3, 12, {{"slbal", 2, 0, 45, ""}, {"splitsquat", 2, 8, 0, ""}, {"sideplank", 2, 0, 30, ""}}},
        {"badminton", "Court stability", "", "badminton", 1, 10, {{"slbal", 2, 0, 30, ""}, {"birddog", 2, 8, 0, ""}}},
    };
    return d;
}

Log withLimit(Joint j, int stage) {
    Log log;
    Limitation l;
    l.id = "l"; l.joint = j; l.side = Side::Right; l.stage = stage; l.updatedAt = 1;
    log.limitations.push_back(l);
    return log;
}

PainReport flare(Joint j, int level, std::vector<std::string> flags = {}) {
    PainReport p;
    p.id = "p"; p.kind = PainKind::FlareUp; p.date = kToday.addDays(-1); p.joint = j; p.level = level;
    p.flags = std::move(flags);
    return p;
}

} // namespace

TEST_CASE("Prehab: no limitation and no sport → no block", "[prehab]") {
    const prehab::Block b = prehab::buildBlock(body::currentState(Log{}, kToday), "", catalog(), data());
    CHECK_FALSE(b.valid);
}

TEST_CASE("Prehab: a knee limitation gets the knee block of its stage", "[prehab]") {
    const Log log = withLimit(Joint::Knee, 2);
    const prehab::Block b = prehab::buildBlock(body::currentState(log, kToday), "badminton", catalog(), data());
    REQUIRE(b.valid);
    CHECK(b.id == "knee-1");                       // stage 2: the stage-3 block is still locked
    CHECK(b.title == "Knee stability · stage 1");
    CHECK(b.reason == "For your knee");
    CHECK(b.items.size() == 4);
    CHECK(b.minutes == 10);
    CHECK(b.weeklyTarget == 3);

    const Log stage3 = withLimit(Joint::Knee, 3);
    CHECK(prehab::buildBlock(body::currentState(stage3, kToday), "", catalog(), data()).id == "knee-3");
}

TEST_CASE("Prehab: a limitation comes before the sport; the sport block is the fallback", "[prehab]") {
    const prehab::Block sport = prehab::buildBlock(body::currentState(Log{}, kToday), "badminton", catalog(), data());
    REQUIRE(sport.valid);
    CHECK(sport.id == "badminton");
    CHECK(sport.title == "Court stability");       // sport blocks have no stage
    CHECK(sport.stage == 0);
    CHECK(sport.reason == "For badminton");
    // A limitation with no block of its own (wrist) falls through to the sport.
    const Log wrist = withLimit(Joint::Wrist, 1);
    CHECK(prehab::buildBlock(body::currentState(wrist, kToday), "badminton", catalog(), data()).id == "badminton");
    CHECK_FALSE(prehab::buildBlock(body::currentState(wrist, kToday), "", catalog(), data()).valid);
}

TEST_CASE("Prehab: a pain drop lowers the stage the block is chosen for", "[prehab]") {
    Log log = withLimit(Joint::Knee, 3);
    log.pain.push_back(flare(Joint::Knee, 7));     // down one stage for 2 weeks
    CHECK(prehab::buildBlock(body::currentState(log, kToday), "", catalog(), data()).id == "knee-1");
    CHECK(prehab::buildBlock(body::currentState(log, kToday.addDays(20)), "", catalog(), data()).id == "knee-3");
}

TEST_CASE("Prehab: no exercise the safety filter rejects is ever in a block", "[prehab]") {
    // Every limitation set over two joints and all stages, with and without a red flag.
    const Catalog c = catalog();
    const prehab::Data d = data();
    for (int knee = 0; knee <= 4; ++knee)
        for (int shoulder = 0; shoulder <= 4; ++shoulder)
            for (int flag = 0; flag < 3; ++flag) {
                Log log;
                if (knee) log = withLimit(Joint::Knee, knee);
                if (shoulder) {
                    Limitation l;
                    l.id = "s"; l.joint = Joint::Shoulder; l.stage = shoulder; l.updatedAt = 1;
                    log.limitations.push_back(l);
                }
                if (flag == 1) log.pain.push_back(flare(Joint::Shoulder, 2, {"Swelling"}));
                if (flag == 2) log.pain.push_back(flare(Joint::Knee, 2, {"Locking"}));
                const body::State st = body::currentState(log, kToday);
                for (const char* sport : {"", "badminton"}) {
                    const prehab::Block b = prehab::buildBlock(st, sport, c, d);
                    if (!b.valid) continue;
                    CHECK(b.items.size() >= prehab::kMinItems);
                    for (const prehab::Item& item : b.items) {
                        INFO("knee " << knee << " shoulder " << shoulder << " flag " << flag << " " << item.exerciseId);
                        REQUIRE(c.exercise(item.exerciseId));
                        CHECK(body::fits(*c.exercise(item.exerciseId), st).ok);
                    }
                }
            }
}

TEST_CASE("Prehab: a red-flagged joint gets no block of its own", "[prehab]") {
    Log log = withLimit(Joint::Knee, 1);
    log.pain.push_back(flare(Joint::Knee, 2, {"Swelling"}));
    const body::State st = body::currentState(log, kToday);
    // Knee blocks are out; the sport block survives only with exercises that don't load the knee.
    const prehab::Block b = prehab::buildBlock(st, "", catalog(), data());
    CHECK_FALSE(b.valid);
}

TEST_CASE("Prehab: items the filter removes shrink the block; too few → no block", "[prehab]") {
    Log log = withLimit(Joint::Knee, 1);
    log.pain.push_back(flare(Joint::Shoulder, 2, {"Heat or redness"}));   // side plank is out
    const prehab::Block b = prehab::buildBlock(body::currentState(log, kToday), "", catalog(), data());
    REQUIRE(b.valid);
    CHECK(b.items.size() == 3);
    CHECK(b.minutes == 7);                         // 10 min × 3/4
    for (const prehab::Item& item : b.items) CHECK(item.exerciseId != "sideplank");
}

TEST_CASE("Prehab: done blocks are this week's prehab sessions — never quest sessions", "[prehab]") {
    Log log;
    auto session = [&](const char* id, Date d, const char* kind) {
        Session s;
        s.id = id; s.date = d; s.kind = kind;
        log.sessions.push_back(s);
    };
    session("a", kToday.addDays(-2), "prehab");    // Monday
    session("b", kToday, "prehab");
    session("c", kToday.addDays(-3), "prehab");    // last week
    session("d", kToday, "strength");
    CHECK(prehab::doneThisWeek(log, kToday) == 2);
    log.sessions[1].deleted = true;
    CHECK(prehab::doneThisWeek(log, kToday) == 1);
}

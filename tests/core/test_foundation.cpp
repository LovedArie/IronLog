// test_foundation.cpp — records, stats, body limitations, sample data.
#include <algorithm>

#include "catch.hpp"

#include "core/Body.h"
#include "core/SampleData.h"
#include "core/Stats.h"

using namespace ironlog;

namespace {

const Date kToday{2026, 11, 23};   // a Monday

StrengthSet set(const char* id, const char* ex, Date d, double lb, int reps, int seconds = 0) {
    StrengthSet s;
    s.id = id; s.exerciseId = ex; s.date = d; s.weight = lb; s.unit = Unit::Lb; s.reps = reps; s.seconds = seconds;
    return s;
}

PainReport pain(const char* id, PainKind kind, Date d, int level, Joint j = Joint::Knee, const char* ex = "") {
    PainReport p;
    p.id = id; p.kind = kind; p.date = d; p.level = level; p.joint = j; p.side = Side::Right; p.exerciseId = ex;
    p.updatedAt = d.toDayNumber();
    return p;
}

Limitation limit(Joint j, int stage) {
    Limitation l;
    l.id = std::string("lim-") + toString(j); l.joint = j; l.side = Side::Right; l.stage = stage; l.updatedAt = 1;
    return l;
}

Exercise exercise(const char* id, Joint j, int stress) {
    Exercise e;
    e.id = id; e.name = id;
    e.stress[static_cast<std::size_t>(j)] = stress;
    return e;
}

} // namespace

TEST_CASE("Records: text forms round-trip", "[records]") {
    Joint j{};
    REQUIRE(jointFromString("Lower back", j));
    CHECK(j == Joint::LowerBack);
    CHECK(std::string(toString(Joint::LowerBack)) == "Lower back");
    Skill s{};
    CHECK(skillFromString("Stamina", s));
    CHECK_FALSE(skillFromString("stamina", s));
    CHECK(toKg(100, Unit::Lb) == Approx(45.359237));
}

TEST_CASE("Records: game mode is the last change, on by default", "[records]") {
    Log log;
    CHECK(gameOn(log));
    GameModeChange off; off.id = "a"; off.date = kToday.addDays(-3); off.on = false;
    log.gameModes.push_back(off);
    CHECK_FALSE(gameOn(log));
    GameModeChange on; on.id = "b"; on.date = kToday; on.on = true;
    log.gameModes.push_back(on);
    CHECK(gameOn(log));
}

TEST_CASE("Stats: Epley e1RM", "[stats]") {
    CHECK(stats::epleyOneRepMax(100, 1) == Approx(100));
    CHECK(stats::epleyOneRepMax(100, 30) == Approx(200));
}

TEST_CASE("Stats: a PR is strictly above every earlier day; the first day is never one", "[stats]") {
    Log log;
    log.sets = {
        set("a", "dbbench", kToday.addDays(-7), 20, 8),
        set("b", "dbbench", kToday.addDays(-5), 20, 8),    // equal: not a PR
        set("c", "dbbench", kToday.addDays(-3), 25, 8),    // PR
        set("d", "dbbench", kToday.addDays(-3), 25, 8),    // same day, same value: only the first
        set("e", "plank", kToday.addDays(-7), 0, 0, 30),
        set("f", "plank", kToday.addDays(-3), 0, 0, 45),   // PR on seconds
    };
    const auto prs = stats::personalRecords(log);
    CHECK(prs.size() == 2);
    CHECK(std::count(prs.begin(), prs.end(), "c") == 1);
    CHECK(std::count(prs.begin(), prs.end(), "f") == 1);
    CHECK(stats::wouldBePr(log, set("x", "dbbench", kToday, 25, 9)));
    CHECK_FALSE(stats::wouldBePr(log, set("x", "dbbench", kToday, 25, 8)));
    CHECK_FALSE(stats::wouldBePr(log, set("x", "goblet", kToday, 25, 8)));   // first ever
}

TEST_CASE("Stats: weekly muscle sets use Monday–Sunday and the half-set rule", "[stats]") {
    Catalog cat;
    Exercise bench;
    bench.id = "dbbench"; bench.mainMuscles = {"chest"}; bench.helperMuscles = {"triceps"};
    cat.exercises.push_back(bench);
    Log log;
    log.sets = {
        set("a", "dbbench", kToday, 20, 8),                 // Monday of this week
        set("b", "dbbench", kToday.addDays(6), 20, 8),      // Sunday of this week
        set("c", "dbbench", kToday.addDays(-1), 20, 8),     // last week
        set("d", "unknown", kToday, 20, 8),
    };
    const auto sets = stats::weeklyMuscleSets(log, cat, kToday.addDays(2));
    CHECK(sets.at("chest") == Approx(2.0));
    CHECK(sets.at("triceps") == Approx(1.0));
    CHECK(stats::classify(9) == stats::VolumeStatus::Below);
    CHECK(stats::classify(10) == stats::VolumeStatus::InRange);
    CHECK(stats::classify(21) == stats::VolumeStatus::Above);
}

TEST_CASE("Body: painAction follows P7", "[body]") {
    using body::PainAction;
    CHECK(body::painAction(3) == PainAction::Keep);
    CHECK(body::painAction(3, 2) == PainAction::Keep);
    CHECK(body::painAction(4) == PainAction::Hold);
    CHECK(body::painAction(3, 4) == PainAction::Drop);    // worse the next morning
    CHECK(body::painAction(5, 5) == PainAction::Hold);
    CHECK(body::painAction(6) == PainAction::Drop);
    CHECK(body::painAction(2, 6) == PainAction::Drop);
}

TEST_CASE("Body: the safety filter respects every limitation's stage", "[body]") {
    Log log;
    log.limitations = {limit(Joint::Knee, 2), limit(Joint::Shoulder, 1)};
    const body::State st = body::currentState(log, kToday);
    CHECK(body::fits(exercise("low", Joint::Knee, 1), st).ok);
    CHECK(body::fits(exercise("med", Joint::Knee, 2), st).ok);
    const body::Fit high = body::fits(exercise("high", Joint::Knee, 3), st);
    CHECK_FALSE(high.ok);
    CHECK(high.joint == Joint::Knee);
    CHECK(high.reason() == "your knee");
    CHECK_FALSE(body::fits(exercise("press", Joint::Shoulder, 2), st).ok);
    CHECK(body::fits(exercise("hip", Joint::Hip, 3), st).ok);   // no hip limitation
}

TEST_CASE("Body: a flare-up above 5 drops the joint one stage for 2 weeks (Q16)", "[body]") {
    Log log;
    log.limitations = {limit(Joint::Knee, 2)};
    log.pain = {pain("p", PainKind::FlareUp, kToday.addDays(-1), 7)};
    body::State st = body::currentState(log, kToday);
    CHECK(st.at(Joint::Knee).stage == 1);
    CHECK(st.at(Joint::Knee).baseStage == 2);
    CHECK_FALSE(body::fits(exercise("revlunge", Joint::Knee, 2), st).ok);
    // Back to the base stage after 14 days.
    st = body::currentState(log, kToday.addDays(14));
    CHECK(st.at(Joint::Knee).stage == 2);
    // The pin shows the number for 7 days.
    const auto pins = body::pins(log, kToday);
    REQUIRE(pins.size() == 1);
    CHECK(pins[0].level == 7);
    CHECK(body::pins(log, kToday.addDays(10)).empty());
    // The next morning asks again.
    REQUIRE(body::pendingMorningCheck(log, kToday).has_value());
    log.pain.push_back(pain("m", PainKind::NextMorning, kToday, 3));
    CHECK_FALSE(body::pendingMorningCheck(log, kToday).has_value());
}

TEST_CASE("Body: a flare-up with no limitation yet adds one at stage 1", "[body]") {
    Log log;
    log.pain = {pain("p", PainKind::FlareUp, kToday, 8, Joint::Shoulder)};
    const body::State st = body::currentState(log, kToday);
    CHECK(st.at(Joint::Shoulder).limited);
    CHECK(st.at(Joint::Shoulder).stage == 1);
}

TEST_CASE("Body: session pain 6/10 takes that exercise out for 2 weeks (Q12)", "[body]") {
    Log log;
    log.limitations = {limit(Joint::Knee, 2)};
    log.pain = {pain("p", PainKind::Session, kToday.addDays(-2), 6, Joint::Knee, "revlunge")};
    const body::State st = body::currentState(log, kToday);
    CHECK(st.isDropped("revlunge"));
    CHECK(st.at(Joint::Knee).stage == 2);   // the joint keeps its stage
    const body::Fit f = body::fits(exercise("revlunge", Joint::Knee, 2), st);
    CHECK_FALSE(f.ok);
    CHECK(f.painDrop);
    CHECK_FALSE(body::currentState(log, kToday.addDays(13)).isDropped("revlunge"));
}

TEST_CASE("Body: worse the next morning also drops the exercise", "[body]") {
    Log log;
    log.pain = {pain("p", PainKind::Session, kToday.addDays(-1), 3, Joint::Knee, "stepup"),
                pain("m", PainKind::NextMorning, kToday, 5)};
    CHECK(body::currentState(log, kToday).isDropped("stepup"));
}

TEST_CASE("Body: a red flag takes out everything loading the joint until cleared (Q17)", "[body]") {
    Log log;
    PainReport flag = pain("p", PainKind::FlareUp, kToday.addDays(-30), 2, Joint::Shoulder);
    flag.flags = {"Swelling"};
    log.pain = {flag};
    body::State st = body::currentState(log, kToday);
    CHECK(st.at(Joint::Shoulder).redFlag);
    const body::Fit f = body::fits(exercise("row", Joint::Shoulder, 1), st);
    CHECK_FALSE(f.ok);
    CHECK(f.redFlag);
    CHECK(body::fits(exercise("squat", Joint::Knee, 3), st).ok);
    log.pain.push_back(pain("c", PainKind::RedFlagCleared, kToday, 0, Joint::Shoulder));
    st = body::currentState(log, kToday);
    CHECK_FALSE(st.at(Joint::Shoulder).redFlag);
}

TEST_CASE("SampleData: deterministic and never dated today or later", "[sample]") {
    const Log a = makeSampleLog(kToday);
    const Log b = makeSampleLog(kToday);
    REQUIRE(a.sets.size() == b.sets.size());
    CHECK(a.sets.size() > 150);
    CHECK(a.sets.front().id == b.sets.front().id);
    for (const StrengthSet& s : a.sets) CHECK(s.date < kToday);
    for (const CardioEntry& c : a.cardio) CHECK(c.date < kToday);
    CHECK(a.profile.onboarded);
    CHECK(body::currentState(a, kToday).at(Joint::Knee).stage == 2);
    CHECK_FALSE(stats::personalRecords(a).empty());
}

#include "core/Program.h"

TEST_CASE("Program: the week ticks done sessions and names strength slots in turn", "[program]") {
    Program p;
    p.slotOrder = {"A", "B"};
    p.week = {{"strength", "Strength"}, {"cardio", "Zone 2 walk"}, {"strength", "Strength"},
              {"cardio", "Zone 2 walk"}, {"strength", "Strength"}};
    Log log;
    auto session = [&](const char* id, Date d, const char* title, const char* kind) {
        Session s;
        s.id = id; s.date = d; s.title = title; s.kind = kind;
        log.sessions.push_back(s);
    };
    session("0", kToday.addDays(-3), "Strength A · home", "strength");   // last week ended on A
    CHECK(program::slotOf("Strength B · gym") == "B");
    CHECK(program::slotOf("Quick session").empty());
    CHECK(program::nextSlot(p, log, kToday) == "B");

    session("1", kToday, "Strength B · home", "strength");
    session("2", kToday.addDays(1), "Zone 2 walk", "cardio");
    const auto week = program::weekStatus(p, log, kToday.addDays(2));
    REQUIRE(week.size() == 5);
    CHECK(week[0].title == "Strength B");
    CHECK(week[0].done);
    CHECK(week[1].done);
    CHECK(week[2].title == "Strength A");
    CHECK_FALSE(week[2].done);
    CHECK_FALSE(week[3].done);
    CHECK(week[4].title == "Strength B");
    CHECK(program::doneInWeek(log, "strength", kToday) == 1);
    CHECK(p.count("strength") == 3);
}

TEST_CASE("Body weight can use another unit than the training weights", "[foundation][units]") {
    Profile p;
    p.units = Unit::Lb;
    CHECK(bodyUnit(p) == Unit::Lb);            // not set: the same unit
    p.kv["units.body"] = "kg";
    CHECK(bodyUnit(p) == Unit::Kg);            // kg on the scale, lb on the dumbbells
    p.units = Unit::Kg;
    CHECK(bodyUnit(p) == Unit::Kg);
    p.kv["units.body"] = "stone";              // unknown words fall back to the training unit
    CHECK(bodyUnit(p) == Unit::Kg);
}

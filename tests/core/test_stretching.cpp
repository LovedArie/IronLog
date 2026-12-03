// test_stretching.cpp — the daily stretch rules (arc42 §8.17, P8). Pure C++.

#include "catch.hpp"

#include <algorithm>

#include "core/Stretching.h"

using namespace ironlog;
using namespace ironlog::stretching;

namespace {

const Date kToday{2026, 11, 25};   // a Wednesday

Stretch timed(const char* id, const char* area, std::vector<std::string> sides = {"Right side", "Left side"}) {
    Stretch s;
    s.id = id; s.name = id; s.area = area; s.sides = std::move(sides);
    return s;
}

Stretch reps(const char* id, const char* area) {
    Stretch s;
    s.id = id; s.name = id; s.area = area; s.reps = "8–10 slow rounds";
    return s;
}

Catalog catalog() {
    Catalog c;
    c.stretches = {timed("neck", "Neck"), timed("towel", "Shoulders"), reps("catcow", "Spine"),
                   timed("child", "Lower back", {"Hold"}),
                   timed("wristflex", "Forearms"), timed("overhead", "Triceps & lats"),
                   timed("butterfly", "Inner thighs", {"Hold"}), timed("sidebend", "Obliques"),
                   timed("kneeschest", "Lower back", {"Hold"}), timed("footroll", "Feet")};
    c.routines = {{"morning", "Morning stretch", {"neck", "towel", "catcow", "child"}, 30},
                  {"addons", "Add-on stretches", {"wristflex", "overhead", "butterfly", "sidebend", "kneeschest", "footroll"}, 30}};
    return c;
}

MobilityEntry entry(const char* id, Date d, const char* routine, std::vector<std::string> done = {}) {
    MobilityEntry m;
    m.id = id; m.date = d; m.routineId = routine; m.minutes = 5;
    for (const std::string& s : done) m.holds[s] = 30;
    return m;
}

} // namespace

TEST_CASE("Stretching: a hold is 15–60 s in steps of 15", "[stretching]") {
    CHECK(clampHold(0) == 15);
    CHECK(clampHold(30) == 30);
    CHECK(clampHold(50) == 45);
    CHECK(clampHold(75) == 60);
}

TEST_CASE("Stretching: the hold is 30 s until ±15 s is remembered per stretch", "[stretching]") {
    Profile p;
    CHECK(holdOf(p, "towel") == 30);
    p.kv[holdKey("towel")] = "45";
    CHECK(holdOf(p, "towel") == 45);
    CHECK(holdOf(p, "neck") == 30);          // only that stretch changed
    p.kv[holdKey("towel")] = "300";
    CHECK(holdOf(p, "towel") == 60);         // never above 60
    p.kv[holdKey("towel")] = "nonsense";
    CHECK(holdOf(p, "towel") == 30);
}

TEST_CASE("Stretching: a two-sided stretch is hold, switch, hold", "[stretching]") {
    const auto steps = stepsFor(timed("neck", "Neck"), 30);
    REQUIRE(steps.size() == 3);
    CHECK(steps[0].phase == Phase::Hold);
    CHECK(steps[0].seconds == 30);
    CHECK(steps[0].label == "Right side");
    CHECK(steps[1].phase == Phase::Switch);
    CHECK(steps[1].seconds == kSwitchSeconds);
    CHECK(steps[1].label == "Switch to Left side");
    CHECK(steps[2].phase == Phase::Hold);
    CHECK(steps[2].side == 1);
}

TEST_CASE("Stretching: a one-position stretch has one hold and no switch", "[stretching]") {
    const auto steps = stepsFor(timed("child", "Lower back", {"Hold"}), 45);
    REQUIRE(steps.size() == 1);
    CHECK(steps[0].seconds == 45);
}

TEST_CASE("Stretching: a rep-based stretch waits for Done instead of a timer", "[stretching]") {
    const auto steps = stepsFor(reps("catcow", "Spine"), 30);
    REQUIRE(steps.size() == 1);
    CHECK(steps[0].phase == Phase::Reps);
    CHECK(steps[0].seconds == 0);
    CHECK(steps[0].label == "8–10 slow rounds");
}

TEST_CASE("Stretching: routine minutes count holds, switches and getting into position", "[stretching]") {
    const Catalog c = catalog();
    Profile p;
    // neck 3+30+5+30, towel 68, catcow 3+45, child 3+30 → 217 s → 4 min
    CHECK(stretchSeconds(*c.stretch("neck"), 30) == 68);
    CHECK(routineMinutes(c, p, c.routine("morning")->stretchIds) == 4);
    p.kv[holdKey("towel")] = "60";            // +60 s
    CHECK(routineMinutes(c, p, c.routine("morning")->stretchIds) == 5);
    CHECK(routineMinutes(c, p, {}) == 0);
}

TEST_CASE("Stretching: the 7 day dots show mornings done, today last", "[stretching]") {
    const Catalog c = catalog();
    Log log;
    log.mobility = {entry("a", kToday, "morning"), entry("b", kToday.addDays(-2), "morning"),
                    entry("c", kToday.addDays(-1), "addons"),           // not the morning routine
                    entry("d", kToday.addDays(-7), "morning")};         // too old
    const auto days = lastSevenDays(log, c, kToday);
    CHECK(days[6]);
    CHECK_FALSE(days[5]);
    CHECK(days[4]);
    CHECK(std::count(days.begin(), days.end(), true) == 2);
}

TEST_CASE("Stretching: a routine stopped before half is logged but not 'done'", "[stretching]") {
    const Catalog c = catalog();
    Log log;
    log.mobility = {entry("a", kToday, "morning", {"neck"})};           // 1 of 4
    CHECK_FALSE(doneOn(log, c, "morning", kToday));
    log.mobility = {entry("a", kToday, "morning", {"neck", "towel"})};  // 2 of 4
    CHECK(doneOn(log, c, "morning", kToday));
    MobilityEntry gone = entry("b", kToday.addDays(-1), "morning");
    gone.deleted = true;
    log.mobility.push_back(gone);
    CHECK_FALSE(doneOn(log, c, "morning", kToday.addDays(-1)));
}

TEST_CASE("Stretching: the cool-down picks add-ons for areas not stretched yet this week (P8)", "[stretching]") {
    const Catalog c = catalog();
    Log log;
    // Monday: the morning routine (Neck, Shoulders, Spine, Lower back) and one add-on (Forearms).
    log.mobility = {entry("a", kToday.addDays(-2), "morning"), entry("b", kToday.addDays(-2), "addons", {"wristflex"})};
    const auto areas = areasThisWeek(log, c, kToday);
    CHECK(areas.count("Lower back") == 1);
    CHECK(areas.count("Forearms") == 1);
    CHECK(areas.count("Feet") == 0);
    // wristflex (Forearms) and kneeschest (Lower back) are covered → skipped.
    const auto picks = coolDownPicks(log, c, kToday);
    CHECK(picks == std::vector<std::string>{"overhead", "butterfly", "sidebend", "footroll"});
    CHECK(routineIds(log, c, "cooldown", kToday) == picks);
    CHECK(routineIds(log, c, "morning", kToday).size() == 4);
}

TEST_CASE("Stretching: last week's stretching doesn't cover this week", "[stretching]") {
    const Catalog c = catalog();
    Log log;
    log.mobility = {entry("a", kToday.addDays(-3), "addons")};   // Sunday of last week
    CHECK(areasThisWeek(log, c, kToday).empty());
    CHECK(coolDownPicks(log, c, kToday).front() == "wristflex");
}

TEST_CASE("Stretching: with every area covered the cool-down still offers 4 add-ons", "[stretching]") {
    const Catalog c = catalog();
    Log log;
    log.mobility = {entry("a", kToday, "addons")};
    CHECK(coolDownPicks(log, c, kToday).size() == static_cast<std::size_t>(kCoolDownPicks));
}

TEST_CASE("Stretching: the reach test is due once per Monday–Sunday week", "[stretching]") {
    Log log;
    CHECK(reachDue(log, kToday));
    CHECK_FALSE(lastReach(log, kToday).has_value());

    MobilityEntry last = entry("a", kToday.addDays(-3), "morning");     // Sunday of last week
    last.reachRight = 9; last.reachLeft = 16;
    log.mobility.push_back(last);
    CHECK(reachDue(log, kToday));
    REQUIRE(lastReach(log, kToday).has_value());
    CHECK(lastReach(log, kToday)->right == 9);
    CHECK(lastReach(log, kToday)->left == 16);

    MobilityEntry now = entry("b", kToday.addDays(-1), "morning");
    now.reachRight = 8; now.reachLeft = 15;
    log.mobility.push_back(now);
    CHECK_FALSE(reachDue(log, kToday));
    CHECK(reachHistory(log).size() == 2);
    CHECK(reachHistory(log).front().right == 9);    // oldest first
}

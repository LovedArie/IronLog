// test_rules.cpp — gates, triggers and goal tests (arc42 §8.19, ADR-027).

#include "catch.hpp"

#include "core/Rules.h"

using namespace ironlog;

namespace {

const Date kToday{2026, 11, 23};   // a Monday

rules::Condition cond(const std::string& text) {
    std::string error;
    const auto c = rules::parseCondition(text, &error);
    INFO(error);
    REQUIRE(c);
    return *c;
}

Catalog catalog() {
    Catalog c;
    Exercise squat;
    squat.id = "squat"; squat.name = "Squat"; squat.compound = true;
    Exercise curl;
    curl.id = "curl"; curl.name = "Curl"; curl.compound = false;
    c.exercises = {squat, curl};
    return c;
}

int counter = 0;
template <typename T>
T withId(T record) {
    record.id = "r" + std::to_string(++counter);
    record.updatedAt = counter;
    return record;
}

void addWalk(Log& log, Date d, int minutes = 30, const char* zone = "zone2") {
    CardioEntry c;
    c.date = d; c.kind = "treadmill"; c.minutes = minutes; c.zone = zone;
    log.cardio.push_back(withId(c));
    Session s;
    s.date = d; s.kind = "cardio"; s.title = "Zone 2 walk"; s.minutes = minutes;
    log.sessions.push_back(withId(s));
}

void addPain(Log& log, Date d, int level, Joint joint = Joint::Knee) {
    PainReport p;
    p.date = d; p.level = level; p.joint = joint; p.kind = PainKind::Session;
    log.pain.push_back(withId(p));
}

void addSet(Log& log, Date d, const char* exercise, double weight, int reps) {
    StrengthSet s;
    s.date = d; s.exerciseId = exercise; s.weight = weight; s.unit = Unit::Lb; s.reps = reps;
    log.sets.push_back(withId(s));
}

void addTest(Log& log, Date d, const char* id, double value) {
    GoalTest g;
    g.date = d; g.testId = id; g.value = value;
    log.goalTests.push_back(withId(g));
}

void answer(Log& log, Date d, const char* trigger, bool accepted) {
    TriggerResponse r;
    r.date = d; r.triggerId = trigger; r.accepted = accepted;
    log.triggers.push_back(withId(r));
}

// Two walks a week for `weeks` weeks, the program started that long ago.
Log walker(int weeks) {
    Log log;
    log.profile.kv["cardio.speedKmh"] = "4.5";
    log.profile.kv["cardio.incline"] = "5";
    log.profile.kv["cardio.baseDate"] = kToday.addDays(-7L * weeks).toIso();
    for (int w = 0; w < weeks; ++w) {
        addWalk(log, kToday.addDays(-7L * w - 2));
        addWalk(log, kToday.addDays(-7L * w - 5));
    }
    return log;
}

rules::RuleSet intervalRules() {
    rules::RuleSet set;
    rules::Gate g;
    g.id = "intervals";
    g.when = {cond("cardio.week >= 5"), cond("walks.week >= 1 for 4 weeks"), cond("pain.max <= 5 for 4 weeks")};
    set.gates = {g};
    rules::Trigger t;
    t.id = "intervals"; t.title = "Intervals, once a week"; t.accept = "Add it";
    t.when = {cond("gate:intervals == 1"), cond("kv:intervals.on == 0")};
    t.effects = {{"intervals.on", "1"}};
    set.triggers = {t};
    return set;
}

rules::Result run(const Log& log, const rules::RuleSet& set, Date today = kToday) {
    return rules::evaluate(log, log.profile, catalog(), set, today);
}

} // namespace

TEST_CASE("Rules: a condition is stat, comparison, number and an optional 'for N weeks'", "[rules]") {
    const rules::Condition a = cond("pain.max:knee <= 3 for 4 weeks");
    CHECK(a.stat == "pain.max");
    CHECK(a.arg == "knee");
    CHECK(a.op == "<=");
    CHECK(a.value == Approx(3));
    CHECK(a.weeks == 4);
    const rules::Condition b = cond("kv:intervals.on == 0");
    CHECK(b.stat == "kv");
    CHECK(b.arg == "intervals.on");
    CHECK(b.weeks == 0);
    CHECK(cond("goal:balance-right >= 30").arg == "balance-right");
    CHECK(cond("walks.week >= 1 for 1 week").weeks == 1);
}

TEST_CASE("Rules: the language is closed — anything else is refused with a reason", "[rules]") {
    std::string error;
    CHECK_FALSE(rules::parseCondition("mood.today >= 3", &error));
    CHECK(error.find("unknown stat") != std::string::npos);
    CHECK_FALSE(rules::parseCondition("pain.max ~ 3", &error));
    CHECK_FALSE(rules::parseCondition("pain.max <= three", &error));
    CHECK_FALSE(rules::parseCondition("pain.max <= 3 for 4 days", &error));
    CHECK_FALSE(rules::parseCondition("pain.max <= 3 for 0 weeks", &error));
    CHECK_FALSE(rules::parseCondition("pain.max <= 3 and walks.week >= 1", &error));
    CHECK_FALSE(rules::parseCondition("system(\"rm\")", &error));
    CHECK_FALSE(rules::parseCondition("", &error));
    for (const std::string& name : rules::knownStats()) CHECK(rules::knownStat(name));
}

TEST_CASE("Rules: 'for N weeks' needs every one of the last N weeks", "[rules]") {
    Log log = walker(4);
    const Catalog c = catalog();
    CHECK(rules::holds(cond("walks.week >= 1 for 4 weeks"), log, log.profile, c, kToday));
    CHECK(rules::holds(cond("walks.week == 2 for 4 weeks"), log, log.profile, c, kToday));
    CHECK_FALSE(rules::holds(cond("walks.week >= 1 for 5 weeks"), log, log.profile, c, kToday));
    // One bad week in the middle breaks the run.
    addPain(log, kToday.addDays(-10), 7);
    CHECK(rules::holds(cond("pain.max <= 5"), log, log.profile, c, kToday));
    CHECK(rules::holds(cond("pain.max <= 5 for 1 weeks"), log, log.profile, c, kToday));
    CHECK_FALSE(rules::holds(cond("pain.max <= 5 for 2 weeks"), log, log.profile, c, kToday));
    // The other joint doesn't count for a knee rule, and the reverse.
    CHECK(rules::holds(cond("pain.max:shoulder <= 3 for 4 weeks"), log, log.profile, c, kToday));
    CHECK_FALSE(rules::holds(cond("pain.max:knee <= 3 for 4 weeks"), log, log.profile, c, kToday));
}

TEST_CASE("Rules: intervals are offered after 4 weeks of base, not before", "[rules]") {
    const rules::RuleSet set = intervalRules();
    const rules::Result early = run(walker(3), set);
    CHECK_FALSE(early.passed("intervals"));
    CHECK(early.offers.empty());

    const rules::Result ready = run(walker(4), set);
    CHECK(ready.passed("intervals"));
    REQUIRE(ready.offers.size() == 1);
    CHECK(ready.offers[0].id == "intervals");
    CHECK_FALSE(ready.offers[0].tests);
    REQUIRE(ready.offers[0].effects.size() == 1);
    CHECK(ready.offers[0].effects[0].key == "intervals.on");
}

TEST_CASE("Rules: a gate needs its criteria, not only its time", "[rules]") {
    const rules::RuleSet set = intervalRules();
    Log skipped = walker(4);
    skipped.cardio.erase(std::remove_if(skipped.cardio.begin(), skipped.cardio.end(), [](const CardioEntry& c) {
        return c.date > kToday.addDays(-14) && c.date <= kToday.addDays(-7);
    }), skipped.cardio.end());
    CHECK_FALSE(run(skipped, set).passed("intervals"));   // a week without a walk

    Log hurt = walker(4);
    addPain(hurt, kToday.addDays(-3), 6);
    CHECK_FALSE(run(hurt, set).passed("intervals"));      // pain above 5
    CHECK(run(hurt, set).offers.empty());
}

TEST_CASE("Rules: an offer never changes anything by itself", "[rules]") {
    const Log log = walker(4);
    const Log before = log;
    const rules::Result r = run(log, intervalRules());
    REQUIRE(r.offers.size() == 1);
    CHECK(log.profile.kv == before.profile.kv);
    CHECK(log.triggers.empty());
}

TEST_CASE("Rules: 'Not now' hides an offer for 7 days, then it comes back", "[rules]") {
    const rules::RuleSet set = intervalRules();
    Log log = walker(4);
    answer(log, kToday, "intervals", false);
    CHECK(run(log, set).offers.empty());
    // Keep walking so the gate still holds a week later.
    for (int d = 1; d <= 7; ++d) if (d % 3 == 0) addWalk(log, kToday.addDays(d));
    CHECK(run(log, set, kToday.addDays(6)).offers.empty());
    CHECK(run(log, set, kToday.addDays(7)).offers.size() == 1);
    // The gate itself stayed passed all along: only the card was hidden.
    CHECK(run(log, set, kToday.addDays(6)).passed("intervals"));
}

TEST_CASE("Rules: a yes ends the offer; a repeating one returns after its time", "[rules]") {
    rules::RuleSet set = intervalRules();
    Log log = walker(4);
    answer(log, kToday, "intervals", true);
    CHECK(run(log, set).offers.empty());
    for (int w = 1; w <= 6; ++w) { addWalk(log, kToday.addDays(7L * w - 2)); }
    CHECK(run(log, set, kToday.addDays(40)).offers.empty());   // never again
    set.triggers[0].repeatDays = 28;
    CHECK(run(log, set, kToday.addDays(27)).offers.empty());
    CHECK(run(log, set, kToday.addDays(28)).offers.size() == 1);
    // What the yes writes (the view model does this) also ends it.
    Log on = walker(4);
    on.profile.kv["intervals.on"] = "1";
    CHECK(run(on, set).offers.empty());
}

TEST_CASE("Rules: the offers come in the rule file's order", "[rules]") {
    rules::RuleSet set = intervalRules();
    rules::Trigger first;
    first.id = "always"; first.when = {cond("kv:never.set == 0")};
    set.triggers.insert(set.triggers.begin(), first);
    const rules::Result r = run(walker(4), set);
    REQUIRE(r.offers.size() == 2);
    CHECK(r.offers[0].id == "always");
    CHECK(r.offers[1].id == "intervals");
}

TEST_CASE("Rules: a lighter week is offered when a compound lift's max falls 3 sessions in a row", "[rules]") {
    rules::RuleSet set;
    rules::Trigger t;
    t.id = "lighter-week"; t.when = {cond("e1rm.falling >= 3")};
    set.triggers = {t};

    Log log;
    addSet(log, kToday.addDays(-9), "squat", 100, 8);
    addSet(log, kToday.addDays(-7), "squat", 100, 7);
    addSet(log, kToday.addDays(-5), "squat", 100, 6);
    CHECK(rules::stat(log, log.profile, catalog(), "e1rm.falling", "", kToday) == Approx(2));
    CHECK(run(log, set).offers.empty());
    addSet(log, kToday.addDays(-2), "squat", 100, 5);
    CHECK(run(log, set).offers.size() == 1);
    // A better session breaks the run.
    addSet(log, kToday.addDays(-1), "squat", 100, 9);
    CHECK(run(log, set).offers.empty());

    // A small (non-compound) lift never asks for a lighter week.
    Log curls;
    for (int i = 0; i < 5; ++i) addSet(curls, kToday.addDays(-10 + 2 * i), "curl", 20, 12 - i);
    CHECK(run(curls, set).offers.empty());
}

TEST_CASE("Rules: a split is offered after 14 weeks of training", "[rules]") {
    rules::RuleSet set;
    rules::Trigger t;
    t.id = "split"; t.when = {cond("program.weeks >= 14"), cond("kv:split.wanted == 0")};
    set.triggers = {t};
    Log log;
    addSet(log, kToday.addDays(-97), "squat", 100, 8);
    CHECK(run(log, set).offers.empty());            // 13 weeks
    CHECK(run(log, set, kToday.addDays(1)).offers.size() == 1);
    CHECK(run(Log{}, set).offers.empty());          // nothing logged: nothing to review
}

TEST_CASE("Rules: jogging is never offered while a limitation keeps impact out", "[rules]") {
    rules::RuleSet set;
    rules::Gate g;
    g.id = "jogging";
    g.when = {cond("impact.blocked == 0"), cond("walk.minutes >= 40 for 2 weeks"), cond("pain.max <= 3 for 8 weeks")};
    set.gates = {g};

    Log log;
    for (int w = 0; w < 2; ++w) addWalk(log, kToday.addDays(-7L * w - 1), 40);
    CHECK(run(log, set).passed("jogging"));

    Log limited = log;
    Limitation knee;
    knee.joint = Joint::Knee; knee.stage = 2; knee.since = kToday.addDays(-60);
    limited.limitations.push_back(withId(knee));
    CHECK_FALSE(run(limited, set).passed("jogging"));
    CHECK(rules::stat(limited, limited.profile, catalog(), "stage", "knee", kToday) == Approx(2));
    CHECK(rules::stat(limited, limited.profile, catalog(), "limited", "knee", kToday) == Approx(1));
    CHECK(rules::stat(limited, limited.profile, catalog(), "limited", "shoulder", kToday) == Approx(0));

    Log shortWalks;
    for (int w = 0; w < 2; ++w) addWalk(shortWalks, kToday.addDays(-7L * w - 1), 35);
    CHECK_FALSE(run(shortWalks, set).passed("jogging"));

    Log sore = log;
    addPain(sore, kToday.addDays(-50), 4, Joint::Shoulder);
    CHECK_FALSE(run(sore, set).passed("jogging"));  // 8 pain-free weeks, any joint
}

TEST_CASE("Rules: the reverse lunge unlocks after 3 pain-free weeks of step-ups", "[rules]") {
    rules::RuleSet set;
    rules::Gate g;
    g.id = "reverse-lunge"; g.kind = "exercise"; g.target = "revlunge";
    g.when = {cond("sets.week:stepup >= 1 for 3 weeks"), cond("pain.max:knee <= 3 for 3 weeks")};
    set.gates = {g};
    Log log;
    for (int w = 0; w < 3; ++w) addSet(log, kToday.addDays(-7L * w - 1), "stepup", 0, 8);
    CHECK(run(log, set).passed("reverse-lunge"));
    Log twinge = log;
    addPain(twinge, kToday.addDays(-11), 4);
    CHECK_FALSE(run(twinge, set).passed("reverse-lunge"));
    CHECK(run(twinge, set, kToday.addDays(10)).passedGates.empty());   // and no step-ups since
}

TEST_CASE("Rules: phase 2 needs the balance test on both legs", "[rules]") {
    rules::RuleSet set;
    rules::Gate g;
    g.id = "phase-2";
    g.when = {cond("goal:balance-right >= 30"), cond("goal:balance-left >= 30"), cond("best.reps:revlunge >= 10")};
    set.gates = {g};
    Log log;
    addSet(log, kToday.addDays(-3), "revlunge", 20, 10);
    addTest(log, kToday.addDays(-2), "balance-right", 34);
    addTest(log, kToday.addDays(-2), "balance-left", 29);
    CHECK_FALSE(run(log, set).passed("phase-2"));
    addTest(log, kToday, "balance-left", 31);        // the newest result counts
    CHECK(run(log, set).passed("phase-2"));
    Log bodyweight;
    addSet(bodyweight, kToday.addDays(-3), "revlunge", 0, 12);
    CHECK(rules::stat(bodyweight, bodyweight.profile, catalog(), "best.reps", "revlunge", kToday) == Approx(0));
}

namespace {

rules::RuleSet testRules() {
    rules::RuleSet set;
    rules::GoalTestDef balance;
    balance.id = "balance"; balance.name = "Single-leg balance"; balance.shortName = "balance"; balance.minutes = 4;
    balance.sides = {{"right", "Right leg"}, {"left", "Left leg"}};
    rules::GoalTestDef reach;
    reach.id = "reach"; reach.name = "Reach test"; reach.shortName = "reach"; reach.minutes = 3;
    reach.sides = {{"right", "Right"}, {"left", "Left"}};
    rules::GoalTestDef gassed;
    gassed.id = "gassed"; gassed.name = "Time before gassed"; gassed.shortName = "time before gassed"; gassed.minutes = 3;
    gassed.when = {cond("sport == 1")};
    set.tests = {balance, reach, gassed};
    return set;
}

} // namespace

TEST_CASE("Rules: goal tests are due every 4 weeks", "[rules]") {
    const rules::RuleSet set = testRules();
    Log log;
    log.profile.sport = "badminton";
    addWalk(log, kToday.addDays(-40));
    for (const char* id : {"balance-right", "balance-left", "reach-right", "reach-left", "gassed"})
        addTest(log, kToday.addDays(-27), id, 20);
    CHECK(run(log, set).testsDue.empty());
    CHECK(run(log, set).offers.empty());

    const rules::Result due = run(log, set, kToday.addDays(1));
    CHECK(due.testsDue == std::vector<std::string>{"balance", "reach", "gassed"});
    REQUIRE(due.offers.size() == 1);
    CHECK(due.offers[0].tests);
    CHECK(due.offers[0].id == rules::kTestsOfferId);
    CHECK(due.offers[0].title == "3 tests \xC2\xB7 about 10 min");
    CHECK(due.offers[0].text == "Balance, reach and time before gassed. They show what's getting better.");

    // One test redone: only the others stay due.
    addTest(log, kToday.addDays(1), "balance-right", 31);
    const rules::Result rest = run(log, set, kToday.addDays(1));
    CHECK(rest.testsDue == std::vector<std::string>{"reach", "gassed"});
    CHECK(rest.offers[0].title == "2 tests \xC2\xB7 about 6 min");
    CHECK(*rules::nextDue(log, set, set.tests[0]) == kToday.addDays(29));
}

TEST_CASE("Rules: the first goal tests come after a week of use, and only tests that fit", "[rules]") {
    const rules::RuleSet set = testRules();
    Log log;
    CHECK(run(log, set).testsDue.empty());           // an empty log: nothing to measure yet
    addWalk(log, kToday.addDays(-6));
    CHECK(run(log, set).testsDue.empty());
    const rules::Result r = run(log, set, kToday.addDays(1));
    CHECK(r.testsDue == std::vector<std::string>{"balance", "reach"});   // no sport: no "gassed"
    CHECK(r.offers[0].text == "Balance and reach. They show what's getting better.");
}

TEST_CASE("Rules: 'Not now' hides the tests card for 7 days; the tests stay due", "[rules]") {
    const rules::RuleSet set = testRules();
    Log log;
    addWalk(log, kToday.addDays(-30));
    answer(log, kToday, rules::kTestsOfferId, false);
    CHECK(run(log, set).offers.empty());
    CHECK(run(log, set).testsDue.size() == 2);
    CHECK(run(log, set, kToday.addDays(7)).offers.size() == 1);
}

TEST_CASE("Rules: a result is compared in words, and smaller is better for the reach gap", "[rules]") {
    CHECK(rules::deltaText(34, 30, false) == "+4 \xE2\x86\x91 better");
    CHECK(rules::deltaText(29, 30, false) == "\xE2\x88\x92" "1 \xE2\x86\x93 worse");
    CHECK(rules::deltaText(8, 9, true) == "\xE2\x88\x92" "1 \xE2\x86\x91 better");
    CHECK(rules::deltaText(10, 9, true) == "+1 \xE2\x86\x93 worse");
    CHECK(rules::deltaText(30, 30, false) == "same");
    CHECK(rules::deltaText(8.5, 9, true) == "\xE2\x88\x92" "0.5 \xE2\x86\x91 better");
}

TEST_CASE("Rules: an effect value 'today+7' becomes a date", "[rules]") {
    CHECK(rules::resolveValue("1", kToday) == "1");
    CHECK(rules::resolveValue("today", kToday) == "2026-11-23");
    CHECK(rules::resolveValue("today+7", kToday) == "2026-11-30");
    CHECK(rules::resolveValue("today-1", kToday) == "2026-11-22");
    CHECK(rules::resolveValue("todayish", kToday) == "todayish");
}

TEST_CASE("Rules: the last test result ignores deleted records", "[rules]") {
    Log log;
    addTest(log, kToday.addDays(-28), "gassed", 20);
    addTest(log, kToday, "gassed", 25);
    CHECK(rules::lastTest(log, "gassed")->value == Approx(25));
    CHECK(rules::lastTest(log, "gassed", kToday)->value == Approx(20));   // before today
    log.goalTests.back().deleted = true;
    CHECK(rules::lastTest(log, "gassed")->value == Approx(20));
    CHECK_FALSE(rules::lastTest(log, "reach-right"));
}

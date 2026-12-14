// test_planner.cpp — planner rules P1–P11 (arc42 §8.5) and the quality
// scenarios Q4, Q12, Q15, Q17. Pure C++: the catalog is built by hand here.

#include "catch.hpp"

#include <algorithm>
#include <random>

#include "core/Planner.h"
#include "core/SampleData.h"

using namespace ironlog;
using planner::Context;
using planner::SessionPlan;

namespace {

const Date kToday{2026, 11, 23};   // a Monday

using Eq = std::vector<std::vector<std::string>>;
struct Stress { Joint joint; int level; };

Exercise ex(const char* id, const char* name, const char* pattern, bool compound, Skill skill, Eq equipment,
            std::vector<Stress> stress, int eff, int sport, std::vector<std::string> alts = {},
            const char* kind = "reps", int seconds = 0, double startLb = 0) {
    Exercise e;
    e.id = id; e.name = name; e.pattern = pattern; e.compound = compound; e.skill = skill;
    e.equipment = std::move(equipment); e.effectiveness = eff; e.sportTransfer = sport; e.alts = std::move(alts);
    e.kind = kind; e.seconds = seconds; e.startWeightLb = startLb; e.why = std::string("Why ") + name;
    e.sets = 3; e.repsLow = 8; e.repsHigh = 12;
    for (const Stress& s : stress) e.stress[static_cast<std::size_t>(s.joint)] = s.level;
    return e;
}

// A cut of data/exercises.json with the same ids, patterns, stress and scores.
Catalog testCatalog() {
    const Eq D{{"Dumbbells"}}, DBox{{"Dumbbells"}, {"Box", "Bench"}}, DBench{{"Dumbbells"}, {"Bench"}},
             Box{{"Box", "Bench"}}, none{};
    Catalog c;
    auto& v = c.exercises;
    v.push_back(ex("boxsquat", "Box squat", "squat", true, Skill::Legs, DBox, {{Joint::Knee, 1}}, 3, 2, {"goblet", "wallsit"}, "reps", 0, 20));
    v.push_back(ex("goblet", "Goblet squat", "squat", true, Skill::Legs, D, {{Joint::Knee, 2}, {Joint::LowerBack, 1}}, 3, 2, {"boxsquat", "wallsit"}, "reps", 0, 20));
    v.push_back(ex("wallsit", "Wall sit", "squat", false, Skill::Legs, none, {{Joint::Knee, 1}}, 2, 1, {"boxsquat"}, "hold", 30));
    v.push_back(ex("legpress", "Leg press", "squat", true, Skill::Legs, {{"Machines"}}, {{Joint::Knee, 2}, {Joint::LowerBack, 1}}, 3, 1, {"boxsquat"}, "reps", 0, 180));
    v.push_back(ex("jumpsquat", "Squat jump", "squat", true, Skill::Legs, none, {{Joint::Knee, 3}, {Joint::Ankle, 3}}, 2, 3, {"boxsquat"}));
    v.back().impact = true; v.back().quiet = false;
    v.push_back(ex("bridge", "Glute bridge", "hinge", false, Skill::Legs, none, {{Joint::LowerBack, 1}}, 2, 2, {"rdl"}));
    v.push_back(ex("rdl", "Romanian deadlift", "hinge", true, Skill::Legs, D, {{Joint::LowerBack, 2}, {Joint::Knee, 1}}, 3, 2, {"bridge"}, "reps", 0, 20));
    v.push_back(ex("stepup", "Low step-up", "lunge", true, Skill::Legs, Box, {{Joint::Knee, 1}, {Joint::Ankle, 1}}, 2, 3, {"boxsquat", "bridge"}));
    v.push_back(ex("revlunge", "Reverse lunge", "lunge", true, Skill::Legs, none, {{Joint::Knee, 2}, {Joint::Ankle, 1}}, 3, 3, {"stepup"}));
    v.back().kneeling = true;
    v.push_back(ex("splitsquat", "Bulgarian split squat", "lunge", true, Skill::Legs, Box, {{Joint::Knee, 3}, {Joint::Hip, 2}}, 3, 3, {"revlunge", "stepup"}));
    v.back().deepBend = true;
    v.push_back(ex("dbbench", "DB bench press", "push", true, Skill::Chest, DBench, {{Joint::Shoulder, 2}, {Joint::Wrist, 1}}, 3, 1, {"pushup"}, "reps", 0, 25));
    v.push_back(ex("pushup", "Push-up", "push", true, Skill::Chest, none, {{Joint::Shoulder, 2}, {Joint::Wrist, 2}}, 3, 1, {"dbbench"}));
    v.push_back(ex("ohp", "DB overhead press", "push", true, Skill::Shoulders, D, {{Joint::Shoulder, 3}}, 3, 3, {"latraise"}, "reps", 0, 15));
    v.back().overhead = true;
    v.push_back(ex("latraise", "Lateral raise", "push", false, Skill::Shoulders, D, {{Joint::Shoulder, 1}}, 2, 1, {}, "reps", 0, 5));
    v.push_back(ex("dbrow", "DB row", "pull", true, Skill::Back, DBench, {{Joint::LowerBack, 1}, {Joint::Shoulder, 1}}, 3, 2, {"ringrow", "bandrow"}, "reps", 0, 25));
    v.push_back(ex("ringrow", "Ring row", "pull", true, Skill::Back, {{"Pull-up bar"}}, {{Joint::Shoulder, 1}, {Joint::Wrist, 1}}, 3, 2, {"dbrow", "bandrow"}));
    v.push_back(ex("bandrow", "Band row", "pull", true, Skill::Back, {{"Bands"}}, {{Joint::Shoulder, 1}}, 2, 2, {"dbrow"}));
    v.push_back(ex("curl", "DB curl", "pull", false, Skill::Arms, D, {{Joint::Wrist, 1}}, 2, 1, {}, "reps", 0, 15));
    v.push_back(ex("plank", "Plank", "core", false, Skill::Core, none, {{Joint::Shoulder, 1}, {Joint::LowerBack, 1}}, 3, 3, {"deadbug"}, "hold", 30));
    v.push_back(ex("deadbug", "Dead bug", "core", false, Skill::Core, none, {}, 2, 2, {"plank"}));
    v.push_back(ex("catcow", "Cat-cow", "mobility", false, Skill::Mobility, none, {{Joint::Wrist, 1}}, 1, 1, {}, "hold", 60));
    v.back().kneeling = true; v.back().sets = 1;
    v.push_back(ex("hipflex", "Hip flexor stretch", "mobility", false, Skill::Mobility, none, {{Joint::Knee, 1}, {Joint::Hip, 1}}, 1, 2, {}, "hold", 45));
    v.back().kneeling = true; v.back().sets = 2;
    v.push_back(ex("walk", "Easy treadmill walk", "cardio", false, Skill::Stamina, {{"Treadmill"}}, {{Joint::Knee, 1}, {Joint::Ankle, 1}}, 2, 2, {}, "hold", 600));
    v.back().sets = 1;
    const struct { const char* id; std::vector<Stress> s; } ramps[] = {
        {"ramp1", {{Joint::Knee, 2}, {Joint::Ankle, 2}}}, {"ramp2", {{Joint::Knee, 1}}},
        {"ramp3", {{Joint::Shoulder, 1}}}, {"ramp4", {{Joint::Knee, 2}, {Joint::Ankle, 2}, {Joint::Shoulder, 2}}}};
    for (const auto& r : ramps) {
        v.push_back(ex(r.id, r.id, "warmup", false, Skill::Stamina, none, r.s, 1, 3, {}, "hold", 180));
        v.back().sets = 1;
    }
    for (Exercise& e : v) {
        e.mainMuscles = {e.skill == Skill::Legs ? "quads" : e.skill == Skill::Chest ? "chest" : e.skill == Skill::Back ? "lats"
                         : e.skill == Skill::Core ? "abs" : e.skill == Skill::Arms ? "biceps" : "frontDelt"};
    }
    c.stretches.push_back({"neck", "Neck side tilt", "Neck", "", {}, "", false, false, ""});
    c.stretches.push_back({"wristflex", "Wrist flexor", "Forearms", "", {}, "", false, false, ""});
    c.stretches.push_back({"butterfly", "Butterfly", "Inner thighs", "", {}, "", false, false, ""});
    c.routines.push_back({"morning", "Morning stretch", {"neck"}, 30});
    c.routines.push_back({"addons", "Add-on stretches", {"wristflex", "butterfly"}, 30});
    return c;
}

Program testProgram() {
    Program p;
    p.id = "badminton";
    p.slotOrder = {"A", "B"};
    p.slotPatterns["A"] = {"squat", "push", "pull", "core"};
    p.slotPatterns["B"] = {"hinge", "lunge", "pull", "push", "core"};
    p.week = {{"strength", "Strength"}, {"cardio", "Zone 2 walk"}, {"strength", "Strength"}};
    return p;
}

Limitation limit(Joint j, int stage) {
    Limitation l;
    l.id = std::string("lim-") + toString(j); l.joint = j; l.side = Side::Right; l.stage = stage; l.updatedAt = 1;
    return l;
}

PainReport pain(const char* id, PainKind kind, Date d, int level, Joint j, const char* exId = "") {
    PainReport p;
    p.id = id; p.kind = kind; p.date = d; p.level = level; p.joint = j; p.side = Side::Right; p.exerciseId = exId;
    p.updatedAt = d.toDayNumber();
    return p;
}

void addSets(Log& log, const char* exId, Date d, double lb, std::vector<int> reps, int seconds = 0) {
    for (int r : reps) {
        StrengthSet s;
        s.id = std::string(exId) + "-" + std::to_string(log.sets.size());
        s.exerciseId = exId; s.date = d; s.weight = lb; s.unit = Unit::Lb; s.reps = r; s.seconds = seconds;
        log.sets.push_back(s);
    }
}

void addSession(Log& log, Date d, const char* title, const char* kind = "strength") {
    Session s;
    s.id = "ses-" + std::to_string(log.sessions.size());
    s.date = d; s.title = title; s.kind = kind;
    log.sessions.push_back(s);
}

SessionPlan build(const Log& log, const Context& ctx, Date today = kToday) {
    static const Catalog cat = testCatalog();
    static const Program prog = testProgram();
    return planner::buildSession(log.profile, ctx, log, cat, prog, body::currentState(log, today), today);
}

Log freshLog() {
    Log log;
    log.profile = defaultProfile();
    return log;
}

bool has(const SessionPlan& p, const std::string& id) {
    return std::any_of(p.items.begin(), p.items.end(), [&](const planner::PlanItem& i) { return i.exerciseId == id; });
}

const planner::PlanItem& item(const SessionPlan& p, const std::string& id) {
    const auto it = std::find_if(p.items.begin(), p.items.end(), [&](const planner::PlanItem& i) { return i.exerciseId == id; });
    REQUIRE(it != p.items.end());
    return *it;
}

Context ctxOf(int minutes, const char* situation = "normal", const char* place = "home") {
    Context c;
    c.minutes = minutes; c.situation = situation; c.place = place;
    return c;
}

} // namespace

TEST_CASE("Planner: a normal day follows the program's slot, compound first, core last", "[planner]") {
    Log log = freshLog();
    const SessionPlan a = build(log, ctxOf(30));
    CHECK(a.title == "Strength A · home");
    CHECK(a.kind == "strength");
    REQUIRE(a.items.size() == 4);
    CHECK(a.items[0].pattern == "squat");
    CHECK(a.items.back().pattern == "core");
    for (const auto& i : a.items) {
        CHECK_FALSE(i.why.empty());
        CHECK_FALSE(i.whyLines.empty());
    }
    // After an A session the next one is B.
    addSession(log, kToday.addDays(-2), "Strength A · home");
    const SessionPlan b = build(log, ctxOf(45));
    CHECK(b.title == "Strength B · home");
    CHECK(has(b, "rdl"));
    bool seenIsolation = false;
    for (const auto& i : b.items) {
        if (!i.compound) seenIsolation = true;
        else CHECK_FALSE(seenIsolation);   // no compound after an isolation or core move
    }
}

TEST_CASE("Planner: never plans an exercise the safety filter rejects (Q4, Q17)", "[planner][property]") {
    static const Catalog cat = testCatalog();
    static const Program prog = testProgram();
    std::mt19937 rng(20261123);
    auto pick = [&](int n) { return static_cast<int>(rng() % static_cast<unsigned>(n)); };
    const int minutes[] = {15, 20, 30, 45, 60, 90};
    const char* situations[] = {"normal", "cramming", "sore", "sport", "one"};
    const char* places[] = {"home", "gym", "limited"};
    const char* near[] = {"Dumbbells", "Mat", "Bands", "Chair", "Treadmill", "None"};
    const char* flags[] = {"Swelling", "Locking"};
    const char* painful[] = {"revlunge", "boxsquat", "dbbench", "dbrow", "plank", "stepup"};

    for (int round = 0; round < 600; ++round) {
        Log log = freshLog();
        log.profile.sport = pick(2) ? "badminton" : "";
        log.profile.sportDays = {pick(7)};
        log.profile.quietOnly = pick(3) == 0;
        if (pick(4) == 0) log.profile.rampStart = kToday.addDays(-pick(30));
        for (int j = 0; j < kJointCount; ++j)
            if (pick(3) == 0) log.limitations.push_back(limit(static_cast<Joint>(j), 1 + pick(4)));
        const int reports = pick(4);
        for (int r = 0; r < reports; ++r) {
            const Joint joint = static_cast<Joint>(pick(kJointCount));
            const std::string id = "p" + std::to_string(r);
            PainReport p = pain(id.c_str(), pick(2) ? PainKind::FlareUp : PainKind::Session,
                                kToday.addDays(-pick(20)), pick(11), joint, painful[pick(6)]);
            if (pick(5) == 0) p.flags = {flags[pick(2)]};
            log.pain.push_back(p);
        }
        if (pick(2)) {   // some history, so progression code runs too
            addSession(log, kToday.addDays(-2), pick(2) ? "Strength A · home" : "Strength B · home");
            addSets(log, "boxsquat", kToday.addDays(-2), 20, {12, 12, 12});
            addSets(log, "dbrow", kToday.addDays(-2), 25, {12, 12, 12});
        }
        if (pick(3) == 0) addSets(log, painful[pick(6)], kToday, 0, {8, 8});   // done today already
        Context ctx = ctxOf(minutes[pick(6)], situations[pick(5)], places[pick(3)]);
        const int n = pick(4);
        for (int i = 0; i < n; ++i) ctx.nearby.push_back(near[pick(6)]);
        if (pick(2)) ctx.sore = {"Legs"};

        const body::State state = body::currentState(log, kToday);
        const SessionPlan plan = planner::buildSession(log.profile, ctx, log, cat, prog, state, kToday);
        INFO("round " << round << " · " << ctx.situation << " · " << ctx.place << " · " << ctx.minutes << " min");
        for (const planner::PlanItem& i : plan.items) {
            const Exercise* e = cat.exercise(i.exerciseId);
            REQUIRE(e);
            INFO(i.exerciseId);
            CHECK(body::fits(*e, state).ok);                              // every limitation, red flag, pain drop
            CHECK(planner::allowed(*e, log.profile, ctx, state));         // + equipment, quiet
            CHECK(i.sets >= 1);
        }
        // Swap offers pass the same filter.
        for (std::size_t i = 0; i < plan.items.size(); ++i)
            for (const std::string& id : planner::swapOptions(plan, i, log.profile, ctx, cat, state))
                CHECK(planner::allowed(*cat.exercise(id), log.profile, ctx, state));
    }
}

TEST_CASE("Planner: a red flag on the shoulder takes out everything that loads it (Q17)", "[planner]") {
    Log log = freshLog();
    PainReport flag = pain("p", PainKind::FlareUp, kToday.addDays(-20), 2, Joint::Shoulder);
    flag.flags = {"Swelling"};
    log.pain = {flag};
    for (const char* place : {"home", "gym"}) {
        const SessionPlan plan = build(log, ctxOf(60, "normal", place));
        static const Catalog cat = testCatalog();
        for (const auto& i : plan.items) CHECK(cat.exercise(i.exerciseId)->stressOn(Joint::Shoulder) == 0);
        CHECK_FALSE(plan.notes.empty());
        CHECK(plan.notes.front().find("red flag") != std::string::npos);
    }
}

TEST_CASE("Planner: an exercise dropped for pain is swapped for an allowed one, and the swap is named (Q12)", "[planner]") {
    Log log = freshLog();
    log.profile.equipment["home"].other.push_back("Box");
    log.limitations = {limit(Joint::Knee, 2)};
    addSession(log, kToday.addDays(-3), "Strength A · home");   // so today is B: hinge, lunge, …
    const SessionPlan before = build(log, ctxOf(45));
    REQUIRE(has(before, "revlunge"));

    log.pain = {pain("p", PainKind::Session, kToday.addDays(-3), 6, Joint::Knee, "revlunge")};
    const SessionPlan after = build(log, ctxOf(45));
    CHECK_FALSE(has(after, "revlunge"));
    CHECK(has(after, "stepup"));
    REQUIRE_FALSE(after.notes.empty());
    CHECK(after.notes.front() == "Swapped for safety: Reverse lunge → Low step-up (for pain last time)");

    // Two weeks later it is back.
    CHECK(has(build(log, ctxOf(45), kToday.addDays(14)), "revlunge"));
}

TEST_CASE("Planner: a limitation's stage decides the variant, with the joint named", "[planner]") {
    Log log = freshLog();
    log.profile.equipment["home"].other.push_back("Box");
    addSession(log, kToday.addDays(-3), "Strength A · home");
    log.limitations = {limit(Joint::Knee, 1)};
    const SessionPlan plan = build(log, ctxOf(45));
    CHECK_FALSE(has(plan, "revlunge"));
    CHECK(has(plan, "stepup"));
    CHECK(plan.notes.front().find("Reverse lunge → Low step-up (for your knee)") != std::string::npos);
    CHECK(plan.limits == "Knee (right) · stage 1");
}

TEST_CASE("Planner: back after a 4-week pause, week 1 plans about 60 % of the sets (Q15)", "[planner]") {
    Log log = freshLog();
    const int normal = [&] { int n = 0; for (const auto& i : build(log, ctxOf(45)).items) n += i.sets; return n; }();
    PausePeriod pause;
    pause.id = "pause"; pause.start = kToday.addDays(-29); pause.end = kToday.addDays(-1); pause.reason = "injured";
    log.pauses = {pause};
    CHECK(planner::rampWeek(log.profile, log, kToday) == 1);
    CHECK(planner::rampFactor(log.profile, log, kToday) == Approx(0.6));
    const SessionPlan week1 = build(log, ctxOf(45));
    int sets = 0;
    for (const auto& i : week1.items) { sets += i.sets; CHECK(i.sets <= 2); }
    CHECK(sets < normal);
    CHECK(sets >= normal / 2);
    CHECK(week1.notes.back().find("60 %") != std::string::npos);
    // Rising each week, full again after four.
    CHECK(planner::rampFactor(log.profile, log, kToday.addDays(7)) == Approx(0.7));
    CHECK(planner::rampFactor(log.profile, log, kToday.addDays(21)) == Approx(0.9));
    CHECK(planner::rampFactor(log.profile, log, kToday.addDays(28)) == Approx(1.0));
    // A short pause starts no ramp; the onboarding answer does.
    log.pauses[0].start = kToday.addDays(-10);
    CHECK(planner::rampWeek(log.profile, log, kToday) == 0);
    log.profile.rampStart = kToday.addDays(-8);
    CHECK(planner::rampWeek(log.profile, log, kToday) == 2);
}

TEST_CASE("Planner: only equipment that is there", "[planner]") {
    static const Catalog cat = testCatalog();
    Log log = freshLog();
    const SessionPlan limited = build(log, ctxOf(30, "normal", "limited"));   // a mat only
    REQUIRE_FALSE(limited.items.empty());
    for (const auto& i : limited.items) {
        CHECK(cat.exercise(i.exerciseId)->equipment.empty());
        CHECK(i.weight == 0.0);
    }
    Context none = ctxOf(20, "cramming");
    none.nearby = {"None"};
    for (const auto& i : build(log, none).items) CHECK(cat.exercise(i.exerciseId)->equipment.empty());
    Context chair = ctxOf(20, "cramming");
    chair.nearby = {"Dumbbells", "Chair"};
    CHECK(has(build(log, chair), "boxsquat"));   // a chair is a box to sit back to
    CHECK(has(build(log, ctxOf(45, "normal", "gym")), "legpress") == false);   // box squat scores higher…
    log.profile.equipment["gym"].dumbbells.clear();
    CHECK(has(build(log, ctxOf(45, "normal", "gym")), "legpress"));            // …until the dumbbells are gone
}

TEST_CASE("Planner: the plan fits the time; the warm-up is never dropped", "[planner]") {
    Log log = freshLog();
    log.profile.equipment["home"].other.push_back("Box");
    for (int minutes : {15, 20, 30, 45, 60, 90}) {
        for (const char* situation : {"normal", "cramming"}) {
            const SessionPlan p = build(log, ctxOf(minutes, situation));
            INFO(situation << " " << minutes);
            CHECK(p.minutes <= minutes);
            CHECK(p.warmupMinutes >= 4);
            CHECK(p.minutes == p.warmupMinutes + p.mainMinutes + p.stretchMinutes);
            REQUIRE_FALSE(p.items.empty());
            if (minutes <= 20) CHECK(p.items.size() <= 3);
        }
    }
    // More time → more work; isolation only shows up when there is room.
    const SessionPlan small = build(log, ctxOf(30)), big = build(log, ctxOf(90));
    CHECK(big.items.size() > small.items.size());
    for (const auto& i : small.items) CHECK((i.compound || i.pattern == "core"));
    CHECK(std::any_of(big.items.begin(), big.items.end(), [](const auto& i) { return !i.compound && i.pattern != "core"; }));
}

TEST_CASE("Planner: cramming is short, compound-only and never asks for more than last time", "[planner]") {
    Log log = freshLog();
    addSets(log, "goblet", kToday.addDays(-2), 20, {12, 12, 12});   // would go up on a normal day
    Context ctx = ctxOf(20, "cramming");
    ctx.nearby = {"Dumbbells"};
    const SessionPlan p = build(log, ctx);
    CHECK(p.title == "Quick session");
    CHECK(p.kind == "strength");
    for (const auto& i : p.items) CHECK(i.compound);
    const auto& squat = item(p, "goblet");
    CHECK(squat.weight == 20.0);
    CHECK(squat.reps == 12);
    CHECK(p.notes.back().find("no PR attempts") != std::string::npos);
}

TEST_CASE("Planner: an exercise already done today is not planned again", "[planner]") {
    Log log = freshLog();
    Context ctx = ctxOf(15, "cramming");
    ctx.nearby = {"Dumbbells", "Chair"};
    REQUIRE(has(build(log, ctx), "boxsquat"));

    // The owner's case: box squat this morning, a second quick session later.
    addSets(log, "boxsquat", kToday, 20, {10, 10});
    const SessionPlan second = build(log, ctx);
    CHECK_FALSE(has(second, "boxsquat"));
    CHECK(has(second, "goblet"));   // the next best squat with what's nearby
    REQUIRE(second.notes.size() >= 2);
    CHECK(second.notes[second.notes.size() - 2] == "Already done today, so not planned again: Box squat.");

    // Yesterday's sets don't count, and tomorrow it is back.
    CHECK(has(build(log, ctx, kToday.addDays(1)), "boxsquat"));

    // A normal day: neither the main picks nor the accessories repeat it.
    addSets(log, "curl", kToday, 15, {10});
    const SessionPlan normal = build(log, ctxOf(90));
    CHECK_FALSE(has(normal, "boxsquat"));
    CHECK_FALSE(has(normal, "curl"));

    // A deleted set is not "done".
    Log undone = freshLog();
    addSets(undone, "boxsquat", kToday, 20, {10});
    undone.sets.back().deleted = true;
    CHECK(has(build(undone, ctx), "boxsquat"));

    // Nothing else fits → a repeat, said out loud, instead of an empty plan.
    Log bare = freshLog();
    Context none = ctxOf(15, "cramming");
    none.nearby = {"None"};
    REQUIRE_FALSE(build(bare, none).items.empty());
    for (const char* id : {"jumpsquat", "pushup"}) addSets(bare, id, kToday, 0, {8});   // every compound move without kit
    const SessionPlan again = build(bare, none);
    REQUIRE_FALSE(again.items.empty());
    CHECK(again.notes.front().find("repeats") != std::string::npos);
}

TEST_CASE("Planner: just one exercise — one move, two sets, a different one each time", "[planner]") {
    static const Catalog cat = testCatalog();
    Log log = freshLog();
    Context ctx = ctxOf(30, "one");
    ctx.nearby = {"Dumbbells", "Chair"};

    const SessionPlan p = build(log, ctx);
    CHECK(p.title == "One exercise");
    CHECK(p.kind == "single");
    REQUIRE(p.items.size() == 1);
    CHECK(p.items[0].exerciseId == "boxsquat");
    CHECK(p.items[0].sets == 2);
    CHECK(p.stretchMinutes == 0);
    CHECK(p.warmupMinutes == 2);
    CHECK(p.minutes == p.warmupMinutes + p.mainMinutes);
    CHECK(p.minutes <= 10);

    // Doing it again and again the same day walks through the movements.
    std::vector<std::string> seen, patterns;
    for (int i = 0; i < 5; ++i) {
        const SessionPlan next = build(log, ctx);
        REQUIRE(next.items.size() == 1);
        const planner::PlanItem& it = next.items[0];
        INFO(it.exerciseId);
        CHECK(std::find(seen.begin(), seen.end(), it.exerciseId) == seen.end());
        CHECK(std::find(patterns.begin(), patterns.end(), it.pattern) == patterns.end());
        seen.push_back(it.exerciseId);
        patterns.push_back(it.pattern);
        addSets(log, it.exerciseId.c_str(), kToday, 0, {8, 8});
    }

    // The movement trained longest ago comes first; no increase on a one-exercise day.
    Log old = freshLog();
    for (const char* id : {"boxsquat", "rdl", "revlunge", "plank"}) addSets(old, id, kToday.addDays(-1), 20, {12, 12, 12});
    addSets(old, "dbrow", kToday.addDays(-2), 25, {12, 12, 12});
    addSets(old, "ohp", kToday.addDays(-6), 15, {12, 12, 12});
    const SessionPlan push = build(old, ctx);
    REQUIRE(push.items.size() == 1);
    CHECK(push.items[0].pattern == "push");
    CHECK(push.items[0].exerciseId == "ohp");
    CHECK(push.items[0].weight == 15.0);
    CHECK(push.items[0].reps == 12);

    // Swap offers the other movements too, all through the safety filter.
    const body::State state = body::currentState(old, kToday);
    const auto options = planner::swapOptions(push, 0, old.profile, ctx, cat, state);
    CHECK(std::find(options.begin(), options.end(), "pushup") != options.end());
    CHECK(std::find(options.begin(), options.end(), "boxsquat") != options.end());
    CHECK(std::find(options.begin(), options.end(), "legpress") == options.end());   // no machine nearby
    SessionPlan swapped = push;
    REQUIRE(planner::swap(swapped, 0, "boxsquat", old.profile, ctx, old, cat, state, kToday));
    CHECK(swapped.items[0].sets == 2);
    CHECK(swapped.items[0].weight == 20.0);

    // It is not a planned strength session: tomorrow is not cut to 2 sets for it.
    Log after = freshLog();
    addSession(after, kToday.addDays(-1), "One exercise", "single");
    for (const auto& i : build(after, ctxOf(45)).items)
        if (i.exerciseId == "boxsquat") CHECK(i.sets == 3);

    // Sport within a day: legs go last.
    Log sporty = freshLog();
    sporty.profile.sport = "badminton";
    sporty.profile.sportDays = {1};
    REQUIRE(build(sporty, ctx).items.size() == 1);
    CHECK(build(sporty, ctx).items[0].pattern == "push");

    // Nothing nearby still gives a bodyweight move.
    Context none = ctxOf(30, "one");
    none.nearby = {"None"};
    REQUIRE(build(log, none).items.size() == 1);
    CHECK(cat.exercise(build(log, none).items[0].exerciseId)->equipment.empty());
}

TEST_CASE("Planner: before my sport is the RAMP warm-up only — no static holds", "[planner]") {
    Log log = freshLog();
    Context ctx = ctxOf(30, "sport");
    ctx.sportName = "Badminton";
    const SessionPlan p = build(log, ctx);
    CHECK(p.title == "Badminton warm-up");
    CHECK(p.kind == "warmup");
    REQUIRE(p.items.size() == 4);
    for (const auto& i : p.items) CHECK(i.pattern == "warmup");
    CHECK(p.warmupMinutes == 0);
    CHECK(p.stretchMinutes == 0);
    CHECK(p.minutes == 12);
    // The safety filter still runs first: a careful knee skips the jog and the footwork.
    log.limitations = {limit(Joint::Knee, 1)};
    const SessionPlan careful = build(log, ctx);
    CHECK_FALSE(has(careful, "ramp1"));
    CHECK(has(careful, "ramp2"));
    CHECK(careful.notes.back().find("ramp1 left out (for your knee)") != std::string::npos);
    // A sport file can name its own warm-up.
    ctx.sportWarmup = {"ramp3"};
    CHECK(build(log, ctx).items.size() == 1);
}

TEST_CASE("Planner: sore or tired gets mobility, an easy walk and light core, away from the sore parts", "[planner]") {
    Log log = freshLog();
    Context ctx = ctxOf(30, "sore");
    ctx.sore = {"Core"};
    const SessionPlan p = build(log, ctx);
    CHECK(p.title == "Recovery");
    CHECK(p.kind == "recovery");
    CHECK(has(p, "catcow"));
    CHECK(has(p, "walk"));
    CHECK_FALSE(has(p, "deadbug"));
    for (const auto& i : p.items) CHECK((i.pattern == "mobility" || i.pattern == "cardio" || i.pattern == "core"));
    CHECK(p.minutes <= 30);
    ctx.sore = {"Back"};
    CHECK(has(build(log, ctx), "deadbug"));
    // Kneeling stretch + a knee that needs care → the pad cue.
    log.limitations = {limit(Joint::Knee, 2)};
    CHECK(item(build(log, ctx), "hipflex").cue.find("Pad your knee") == 0);
}

TEST_CASE("Planner: double progression, one change at a time, only weights that exist", "[planner]") {
    Log log = freshLog();   // home dumbbells: 5, 10, 15, 20, 25 lb
    const Date last = kToday.addDays(-4);

    // First time: the start weight, bottom of the range.
    const auto& first = item(build(log, ctxOf(30)), "boxsquat");
    CHECK(first.weight == 20.0);
    CHECK(first.reps == 8);
    CHECK_FALSE(first.isNew);   // an empty log has nothing "new"

    // Not every set at the top → same weight, reps go up.
    addSets(log, "boxsquat", last, 20, {10, 10, 9});
    auto squat = item(build(log, ctxOf(30)), "boxsquat");
    CHECK(squat.weight == 20.0);
    CHECK(squat.reps == 10);

    // Every set at the top → the next dumbbell, reps back to the bottom.
    log.sets.clear();
    addSets(log, "boxsquat", last, 20, {12, 12, 12});
    squat = item(build(log, ctxOf(30)), "boxsquat");
    CHECK(squat.weight == 25.0);
    CHECK(squat.reps == 8);

    // At the heaviest dumbbell: weight and reps stay; the rep gets harder (P11).
    log.sets.clear();
    addSets(log, "boxsquat", last, 25, {12, 12, 12});
    squat = item(build(log, ctxOf(30)), "boxsquat");
    CHECK(squat.weight == 25.0);
    CHECK(squat.reps == 12);
    CHECK(squat.cue.find("lower for 3 s") != std::string::npos);
    addSets(log, "boxsquat", last.addDays(2), 25, {12, 12, 12});
    CHECK(item(build(log, ctxOf(30)), "boxsquat").cue.find("pause 1 s") != std::string::npos);

    // A weight logged elsewhere is snapped to one that exists here.
    log.sets.clear();
    addSets(log, "boxsquat", last, 40, {8, 8, 8});
    CHECK(item(build(log, ctxOf(30)), "boxsquat").weight == 25.0);

    // Holds grow by 5 s once every hold reached the target.
    addSets(log, "plank", last, 0, {0, 0, 0}, 30);
    CHECK(item(build(log, ctxOf(30)), "plank").seconds == 35);

    // Other exercises now count as new.
    CHECK(item(build(log, ctxOf(30)), "ohp").isNew);
}

TEST_CASE("Planner: a joint on hold gets no increases", "[planner]") {
    Log log = freshLog();
    addSets(log, "boxsquat", kToday.addDays(-4), 20, {12, 12, 12});
    log.pain = {pain("p", PainKind::FlareUp, kToday.addDays(-2), 4, Joint::Knee)};   // 4–5 → hold
    const auto& squat = item(build(log, ctxOf(30)), "boxsquat");
    CHECK(squat.weight == 20.0);
    CHECK(squat.reps == 12);
}

TEST_CASE("Planner: no hard leg session within 24 h before the sport", "[planner]") {
    Log log = freshLog();
    log.profile.sport = "badminton";
    log.profile.sportDays = {1};   // Tuesday; today is Monday
    addSets(log, "boxsquat", kToday.addDays(-4), 20, {12, 12, 12});
    CHECK(planner::sportWithin24h(log.profile, kToday));
    const SessionPlan p = build(log, ctxOf(45));
    for (const auto& i : p.items)
        if (i.pattern == "squat" || i.pattern == "hinge" || i.pattern == "lunge") CHECK(i.sets <= 2);
    CHECK(item(p, "boxsquat").weight == 20.0);   // no increase either
    CHECK(item(p, "ohp").sets == 3);        // the upper body is not held back
    CHECK_FALSE(planner::sportWithin24h(log.profile, kToday.addDays(2)));
}

TEST_CASE("Planner: swap offers the same movement inside the limits, and keeps the sets", "[planner]") {
    static const Catalog cat = testCatalog();
    Log log = freshLog();
    log.limitations = {limit(Joint::Knee, 1)};
    const Context ctx = ctxOf(30);
    const body::State state = body::currentState(log, kToday);
    SessionPlan p = build(log, ctx);
    REQUIRE(p.items[0].exerciseId == "boxsquat");
    const auto options = planner::swapOptions(p, 0, log.profile, ctx, cat, state);
    CHECK(std::find(options.begin(), options.end(), "goblet") == options.end());
    CHECK(std::find(options.begin(), options.end(), "jumpsquat") == options.end());
    CHECK(std::find(options.begin(), options.end(), "wallsit") != options.end());
    CHECK_FALSE(planner::swap(p, 0, "goblet", log.profile, ctx, log, cat, state, kToday));
    CHECK(p.items[0].exerciseId == "boxsquat");

    Log free = freshLog();
    const body::State open = body::currentState(free, kToday);
    SessionPlan q = build(free, ctx);
    REQUIRE(q.items[0].exerciseId == "boxsquat");
    const int setsBefore = q.items[0].sets;
    REQUIRE(planner::swap(q, 0, "wallsit", free.profile, ctx, free, cat, open, kToday));
    CHECK(q.items[0].name == "Wall sit");
    CHECK(q.items[0].kind == "hold");
    CHECK(q.items[0].sets == setsBefore);
}

TEST_CASE("Planner: the cool-down names add-on stretches for areas not stretched this week (P8)", "[planner]") {
    Log log = freshLog();
    CHECK(build(log, ctxOf(30)).cooldown == std::vector<std::string>{"Wrist flexor", "Butterfly"});
    MobilityEntry m;
    m.id = "m"; m.date = kToday; m.routineId = "addons"; m.holds["wristflex"] = 30;
    log.mobility = {m};
    CHECK(build(log, ctxOf(30)).cooldown.empty());   // the add-ons routine covered both areas
}

TEST_CASE("Planner: an exercise behind a gate that hasn't passed is never planned (ADR-027)", "[planner]") {
    const Log log = freshLog();
    for (int minutes : {30, 45, 60}) {
        const SessionPlan open = build(log, ctxOf(minutes));
        REQUIRE_FALSE(open.items.empty());
        // Lock whatever came first: the plan must find something else for that slot.
        Context ctx = ctxOf(minutes);
        ctx.locked = {open.items.front().exerciseId};
        const SessionPlan locked = build(log, ctx);
        for (const auto& item : locked.items) CHECK(item.exerciseId != ctx.locked.front());
    }
}

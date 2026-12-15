// test_game.cpp — game rules v2 (arc42 §8.6): XP, levels, decay, pauses,
// the weekly quest, rest tokens and the streak. Everything is derived.

#include "catch.hpp"

#include "core/Game.h"
#include "core/SampleData.h"

using namespace ironlog;

namespace {

const Date kDay{2026, 11, 23};   // a Monday

Catalog catalog() {
    Catalog c;
    Exercise bench;
    bench.id = "bench"; bench.skill = Skill::Chest; bench.mainMuscles = {"chest"}; bench.helperMuscles = {"triceps"};
    Exercise squat;
    squat.id = "squat"; squat.skill = Skill::Legs; squat.mainMuscles = {"quads", "glutes"};
    c.exercises = {bench, squat};
    return c;
}

int g_id = 0;

void addSet(Log& log, const char* ex, Date d, double lb = 20, int reps = 8, const char* session = "") {
    StrengthSet s;
    s.id = "s" + std::to_string(++g_id); s.exerciseId = ex; s.date = d; s.weight = lb; s.reps = reps; s.sessionId = session;
    log.sets.push_back(s);
}

void addSession(Log& log, Date d, const char* kind, const char* title = "Strength A") {
    Session s;
    s.id = "n" + std::to_string(++g_id); s.date = d; s.kind = kind; s.title = title;
    log.sessions.push_back(s);
}

void addPause(Log& log, Date start, int days, const char* reason) {
    PausePeriod p;
    p.id = "p" + std::to_string(++g_id); p.start = start; p.end = start.addDays(days - 1); p.reason = reason;
    log.pauses.push_back(p);
}

void addMode(Log& log, Date d, bool on) {
    GameModeChange g;
    g.id = "g" + std::to_string(++g_id); g.date = d; g.on = on; g.updatedAt = g_id;
    log.gameModes.push_back(g);
}

Program twoPerWeek() {
    Program p;
    p.slotOrder = {"A", "B"};
    p.week = {{"strength", "Strength"}, {"cardio", "Zone 2 walk"}};
    return p;
}

// A week with its quest done.
void fullWeek(Log& log, Date monday) {
    addSession(log, monday, "strength");
    addSession(log, monday.addDays(1), "cardio", "Zone 2 walk");
}

double xp(const Log& log, Skill s, Date today) { return game::computeSheet(log, catalog(), today).at(s).xp; }

} // namespace

TEST_CASE("Game: a set gives 10 XP to its skill and 5 to each skill it helps", "[game]") {
    Log log;
    addSet(log, "bench", kDay);
    const game::SkillSheet sheet = game::computeSheet(log, catalog(), kDay);
    CHECK(sheet.at(Skill::Chest).xp == Approx(10));
    CHECK(sheet.at(Skill::Arms).xp == Approx(5));       // triceps help
    CHECK(sheet.at(Skill::Legs).xp == Approx(0));
    CHECK_FALSE(sheet.at(Skill::Legs).trained);
}

TEST_CASE("Game: warm-up sets, unknown exercises and pain reports earn nothing", "[game]") {
    Log log;
    addSet(log, "bench", kDay);
    log.sets.back().type = "warmup";
    addSet(log, "mystery", kDay);
    PainReport p;
    p.id = "pain"; p.date = kDay; p.level = 7; p.kind = PainKind::FlareUp;
    log.pain.push_back(p);
    const game::SkillSheet sheet = game::computeSheet(log, catalog(), kDay);
    for (const game::SkillState& s : sheet.skills) CHECK(s.xp == Approx(0));
    CHECK(sheet.totalLevel == kSkillCount);   // everyone starts at level 1
}

TEST_CASE("Game: a personal record adds 25 XP", "[game]") {
    Log log;
    addSet(log, "squat", kDay.addDays(-2), 20, 8);
    addSet(log, "squat", kDay, 25, 8);                  // beats the earlier day
    CHECK(xp(log, Skill::Legs, kDay) == Approx(10 + 10 + 25));
}

TEST_CASE("Game: cardio, badminton, stretching and goal tests give XP per the table", "[game]") {
    Log log;
    CardioEntry walk;
    walk.id = "c1"; walk.date = kDay; walk.minutes = 30; walk.zone = "zone2"; walk.kind = "treadmill";
    CardioEntry game_;
    game_.id = "c2"; game_.date = kDay; game_.minutes = 60; game_.kind = "badminton"; game_.zone = "hard";
    log.cardio = {walk, game_};
    MobilityEntry stretch;
    stretch.id = "m1"; stretch.date = kDay; stretch.minutes = 12;
    log.mobility = {stretch};
    GoalTest balance;
    balance.id = "t1"; balance.date = kDay; balance.testId = "balance-right"; balance.value = 30;
    log.goalTests = {balance};
    const game::SkillSheet sheet = game::computeSheet(log, catalog(), kDay);
    CHECK(sheet.at(Skill::Stamina).xp == Approx(30 * 2 + 60 * 3));
    CHECK(sheet.at(Skill::Mobility).xp == Approx(24));
    CHECK(sheet.at(Skill::Legs).xp == Approx(10));
}

TEST_CASE("Game: each level costs 20 % more than the last (ADR-039)", "[game]") {
    CHECK(game::balance().version == 3);
    const int costs[] = {50, 60, 72, 86, 104, 124, 149, 179, 215, 258};
    for (int l = 1; l <= 10; ++l) CHECK(game::costOfLevel(l) == Approx(costs[l - 1]));
    CHECK(game::levelForXp(0) == 1);
    CHECK(game::levelForXp(49) == 1);
    CHECK(game::levelForXp(50) == 2);
    CHECK(game::levelForXp(109) == 2);
    CHECK(game::levelForXp(110) == 3);
    CHECK(game::xpForLevel(1) == Approx(0));
    CHECK(game::xpForLevel(4) == Approx(182));
    CHECK(game::xpForLevel(10) == Approx(1039));
    CHECK(game::xpForLevel(30) == Approx(49202));
    // The two functions agree at every border.
    for (int l = 2; l <= 40; ++l) {
        CHECK(game::levelForXp(game::xpForLevel(l)) == l);
        CHECK(game::levelForXp(game::xpForLevel(l) - 1) == l - 1);
    }
    // Logarithmic: the same work again adds fewer and fewer levels.
    // 100 XP a week: year 1 → level 17, six years → level 27.
    CHECK(game::levelForXp(5200) == 17);
    CHECK(game::levelForXp(6 * 5200) == 27);
    int last = 1000;
    for (int year = 1; year <= 8; ++year) {
        const int won = game::levelForXp(5200.0 * year) - game::levelForXp(5200.0 * (year - 1));
        CHECK(won <= last);
        last = won;
    }
    Log log;
    for (int i = 0; i < 6; ++i) addSet(log, "squat", kDay);   // 60 XP → level 2, 10 into it
    const game::SkillState legs = game::computeSheet(log, catalog(), kDay).at(Skill::Legs);
    CHECK(legs.level == 2);
    CHECK(legs.intoLevel == Approx(10));
    CHECK(legs.levelCost == Approx(60));
    CHECK(legs.toNext == 5);                                  // 50 XP = 5 sets
}

TEST_CASE("Game: nothing fades for 14 days, with a warning 3 days before", "[game]") {
    Log log;
    for (int i = 0; i < 10; ++i) addSet(log, "squat", kDay);
    game::SkillState s = game::computeSheet(log, catalog(), kDay.addDays(11)).at(Skill::Legs);
    CHECK(s.xp == Approx(100));
    CHECK(s.fadesInDays == -1);
    s = game::computeSheet(log, catalog(), kDay.addDays(12)).at(Skill::Legs);
    CHECK(s.fadesInDays == 3);
    CHECK_FALSE(s.fading);
    s = game::computeSheet(log, catalog(), kDay.addDays(14)).at(Skill::Legs);
    CHECK(s.xp == Approx(100));
    CHECK(s.fadesInDays == 1);
    s = game::computeSheet(log, catalog(), kDay.addDays(15)).at(Skill::Legs);
    CHECK(s.xp == Approx(99.5));                              // −0.5 % on day 15
    CHECK(s.fading);
    CHECK(s.comeback);
}

TEST_CASE("Game: decay never goes below half of the skill's best", "[game]") {
    Log log;
    for (int i = 0; i < 10; ++i) addSet(log, "squat", kDay);
    const game::SkillState s = game::computeSheet(log, catalog(), kDay.addDays(3 * 365)).at(Skill::Legs);
    CHECK(s.xp == Approx(50));
    CHECK(s.peak == Approx(100));
    CHECK_FALSE(s.fading);                                    // at the floor: nothing left to lose
}

TEST_CASE("Game: XP counts double while a skill is below its best", "[game]") {
    Log log;
    for (int i = 0; i < 10; ++i) addSet(log, "squat", kDay);
    const Date back = kDay.addDays(3 * 365);                  // at the floor: 50 of 100
    addSet(log, "squat", back);
    CHECK(xp(log, Skill::Legs, back) == Approx(70));          // +20, not +10
    for (int i = 0; i < 2; ++i) addSet(log, "squat", back);   // 110: past the peak on the 2nd set
    addSet(log, "squat", back);
    CHECK(xp(log, Skill::Legs, back) == Approx(120));         // the last set is +10 again
}

TEST_CASE("Game: 21 days in an exams pause — no decay, streak kept (Q5)", "[game]") {
    const Program p = twoPerWeek();
    Log log;
    const Date start = kDay.addDays(-28);                     // a Monday
    for (int i = 0; i < 10; ++i) addSet(log, "squat", start);
    fullWeek(log, start);
    addPause(log, start.addDays(7), 21, "exams");
    CHECK(xp(log, Skill::Legs, kDay) == Approx(100));         // 28 days later, 21 of them paused
    CHECK(game::computeSheet(log, catalog(), kDay).at(Skill::Legs).fadesInDays == -1);
    CHECK(game::streak(p, log, kDay).weeks == 4);             // 1 done week + 3 paused weeks
    // Without the pause the same gap fades and breaks the streak.
    log.pauses.clear();
    CHECK(xp(log, Skill::Legs, kDay) < 100);
    CHECK(game::streak(p, log, kDay).weeks == 0);
}

TEST_CASE("Game: each pause reason has its cap", "[game]") {
    CHECK(game::pauseCap("exams") == 21);
    CHECK(game::pauseCap("sick") == 14);
    CHECK(game::pauseCap("injured") == 42);
    CHECK(game::pauseCap("travel") == 21);
    Log log;
    addPause(log, kDay, 60, "sick");                          // asked for 60, protected for 14
    CHECK(game::pauseOn(log, kDay.addDays(13)) != nullptr);
    CHECK(game::pauseOn(log, kDay.addDays(14)) == nullptr);
    for (const char* reason : {"exams", "sick", "injured", "travel"}) {
        Log l;
        for (int i = 0; i < 10; ++i) addSet(l, "squat", kDay);
        addPause(l, kDay.addDays(1), game::pauseCap(reason), reason);
        INFO(reason);
        CHECK(xp(l, Skill::Legs, kDay.addDays(game::pauseCap(reason) + 14)) == Approx(100));
    }
}

TEST_CASE("Game: game off for 60 days — levels include everything, no decay for the off time (Q10)", "[game]") {
    Log log;
    for (int i = 0; i < 10; ++i) addSet(log, "squat", kDay);
    addMode(log, kDay.addDays(1), false);
    addSet(log, "bench", kDay.addDays(30));                   // trained while off
    addMode(log, kDay.addDays(61), true);
    const game::SkillSheet sheet = game::computeSheet(log, catalog(), kDay.addDays(61));
    CHECK(sheet.at(Skill::Legs).xp == Approx(100));           // 60 idle days, none counted
    CHECK(sheet.at(Skill::Chest).xp == Approx(10));           // nothing lost
    CHECK_FALSE(sheet.at(Skill::Legs).fading);
    // While it is off nothing is "fading" either.
    CHECK(game::frozenOn(log, kDay.addDays(30)));
    CHECK(game::computeSheet(log, catalog(), kDay.addDays(40)).at(Skill::Legs).fadesInDays == -1);
}

TEST_CASE("Game: the same log gives the same sheet (derived state)", "[game]") {
    Catalog c = catalog();
    Exercise e;
    for (const char* id : {"boxsquat", "dbbench", "dbrow", "plank", "rdl", "pushup", "stepup", "ringrow", "sideplank"}) {
        e.id = id; e.skill = Skill::Legs; e.mainMuscles = {"quads"};
        c.exercises.push_back(e);
    }
    const Log log = makeSampleLog(kDay);
    const game::SkillSheet a = game::computeSheet(log, c, kDay);
    const game::SkillSheet b = game::computeSheet(log, c, kDay);
    CHECK(a.totalLevel == b.totalLevel);
    CHECK(a.totalLevel > kSkillCount);
    CHECK(a.at(Skill::Stamina).xp == b.at(Skill::Stamina).xp);
    CHECK(a.at(Skill::Mobility).level > 1);
}

TEST_CASE("Game: a session's gain lists skills, level-ups and PRs for the reveal", "[game]") {
    Log log;
    addSet(log, "squat", kDay.addDays(-2), 20, 8, "old");
    for (int i = 0; i < 4; ++i) addSet(log, "squat", kDay, 25, 8, "new");   // first one is a PR
    addSet(log, "bench", kDay, 20, 8, "new");
    const game::SessionGain g = game::sessionGain(log, catalog(), "new", kDay);
    CHECK(g.total == 40 + 25 + 10 + 5);
    REQUIRE(g.skills.size() == 3);
    CHECK(g.skills[0].skill == Skill::Legs);
    CHECK(g.skills[0].gained == 65);
    CHECK(g.skills[0].levelBefore == 1);
    CHECK(g.skills[0].levelAfter == 2);                       // 10 + 65 = 75 XP
    REQUIRE(g.prs.size() == 1);
    CHECK(g.prs[0] == "squat");
    CHECK(game::sessionGain(log, catalog(), "", kDay).total == 0);
    CHECK(game::xpOnDays(log, catalog(), kDay, kDay, kDay) == g.total);
    CHECK(game::xpOnDays(log, catalog(), kDay, kDay, kDay, static_cast<int>(Skill::Chest)) == 10);
}

TEST_CASE("Game: the XP preview of a plan uses the same per-set rule", "[game]") {
    CHECK(game::previewXp(catalog(), {{"bench", 3}, {"squat", 2}, {"nope", 5}}) == 3 * 15 + 2 * 10);
}

TEST_CASE("Game: the weekly quest is the program's week; pauses change it", "[game]") {
    const Program p = twoPerWeek();
    Log log;
    addSession(log, kDay, "strength");
    game::Quest q = game::weeklyQuest(p, log, kDay.addDays(3));
    REQUIRE(q.items.size() == 2);
    CHECK(q.done == 1);
    CHECK_FALSE(q.complete);
    addSession(log, kDay.addDays(1), "cardio", "Zone 2 walk");
    CHECK(game::weeklyQuest(p, log, kDay).complete);

    Log exams;
    addPause(exams, kDay, 7, "exams");
    q = game::weeklyQuest(p, exams, kDay);
    CHECK(q.pauseReason == "exams");
    CHECK(q.items.size() == 3);                               // 2 strength + 1 cardio
    Log travel;
    addPause(travel, kDay, 7, "travel");
    addSession(travel, kDay, "cardio", "Zone 2 walk");
    q = game::weeklyQuest(p, travel, kDay);
    CHECK(q.items.size() == 1);
    CHECK(q.complete);
    Log sick;
    addPause(sick, kDay, 7, "sick");
    q = game::weeklyQuest(p, sick, kDay);
    CHECK(q.none);
    CHECK_FALSE(q.complete);
}

TEST_CASE("Game: a done quest earns a rest token, the bank holds 2", "[game]") {
    const Program p = twoPerWeek();
    Log log;
    for (int w = 4; w >= 1; --w) fullWeek(log, kDay.addDays(-7 * w));
    const game::Streak s = game::streak(p, log, kDay);
    CHECK(s.weeks == 4);
    CHECK(s.tokens == 2);
    CHECK(s.toSpend.empty());
}

TEST_CASE("Game: a rest token keeps a missed week; without one the streak restarts", "[game]") {
    const Program p = twoPerWeek();
    Log log;
    fullWeek(log, kDay.addDays(-28));                         // done → 1 token
    //                 week −21: missed → token spent
    //                 week −14: missed → no token left → streak 0
    fullWeek(log, kDay.addDays(-7));                          // done
    game::Streak s = game::streak(p, log, kDay);
    CHECK(s.weeks == 1);
    CHECK(s.tokens == 1);
    REQUIRE(s.toSpend.size() == 1);
    CHECK(s.toSpend[0] == kDay.addDays(-21));
    // Once the spend is recorded it is not asked for again.
    RestTokenUse use;
    use.id = "u"; use.week = kDay.addDays(-21);
    log.tokenUses.push_back(use);
    CHECK(game::streak(p, log, kDay).toSpend.empty());

    // A set logged later for a past day restores that week (and its token).
    fullWeek(log, kDay.addDays(-14));
    s = game::streak(p, log, kDay);
    CHECK(s.weeks == 4);                                      // done, token, done, done
    CHECK(s.tokens == 2);
}

TEST_CASE("Game: rest days never break the streak; the running week counts once done", "[game]") {
    const Program p = twoPerWeek();
    Log log;
    fullWeek(log, kDay.addDays(-7));
    CHECK(game::streak(p, log, kDay.addDays(4)).weeks == 1);  // nothing yet this week: still 1
    fullWeek(log, kDay);
    CHECK(game::streak(p, log, kDay.addDays(4)).weeks == 2);
    CHECK(game::streak(Program{}, Log{}, kDay).weeks == 0);
}

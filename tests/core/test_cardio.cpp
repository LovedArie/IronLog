// test_cardio.cpp — the cardio program (arc42 §8.20, ADR-029).

#include "catch.hpp"

#include <cmath>

#include "core/Cardio.h"

using namespace ironlog;

namespace {

const Date kToday{2026, 11, 23};   // a Monday

cardio::Base base(double mph = 2.8, double incline = 5, Date start = kToday.addDays(-28)) {
    cardio::Base b;
    b.valid = true; b.speedKmh = mph * cardio::kMphToKmh; b.incline = incline; b.start = start; b.tested = start;
    return b;
}

CardioEntry walk(const char* id, Date d, const char* zone = "zone2") {
    CardioEntry c;
    c.id = id; c.date = d; c.kind = "treadmill"; c.minutes = 35; c.zone = zone;
    return c;
}

} // namespace

TEST_CASE("Cardio: the base comes from the profile's talk-test values", "[cardio]") {
    Profile p;
    CHECK_FALSE(cardio::baseOf(p).valid);
    p.kv["cardio.speedKmh"] = "4.5";
    p.kv["cardio.incline"] = "5";
    CHECK_FALSE(cardio::baseOf(p).valid);            // no start date yet
    p.kv["cardio.baseDate"] = "2026-10-26";
    const cardio::Base b = cardio::baseOf(p);
    REQUIRE(b.valid);
    CHECK(b.speedKmh == Approx(4.5));
    CHECK(b.incline == Approx(5));
    CHECK(b.tested == b.start);                      // no redo yet
    p.kv["cardio.testDate"] = "2026-11-20";
    CHECK(cardio::baseOf(p).tested == Date{2026, 11, 20});
    CHECK(cardio::baseOf(p).start == Date{2026, 10, 26});
}

TEST_CASE("Cardio: the table adds 5 min until 40, then speed and incline take turns", "[cardio]") {
    const auto rows = cardio::steps(base(), 8);
    REQUIRE(rows.size() == 8);
    CHECK(rows[0].minutes == 25);
    CHECK(rows[0].change == cardio::Change::Baseline);
    CHECK(rows[3].minutes == 40);
    CHECK(rows[3].firstWeek == 7);
    CHECK(rows[3].lastWeek == 8);
    CHECK(rows[4].change == cardio::Change::Speed);
    CHECK(rows[4].minutes == 40);
    CHECK(rows[4].speedKmh == Approx(3.0 * cardio::kMphToKmh));
    CHECK(rows[5].change == cardio::Change::Incline);
    CHECK(rows[5].incline == Approx(6));
    CHECK(rows[6].change == cardio::Change::Speed);
}

TEST_CASE("Cardio: every step changes exactly one thing (P10)", "[cardio]") {
    for (double mph : {2.0, 2.8, 3.6}) {
        const auto rows = cardio::steps(base(mph, 3), 20);
        for (std::size_t i = 1; i < rows.size(); ++i) {
            const int changes = (rows[i].minutes != rows[i - 1].minutes)
                              + (std::fabs(rows[i].speedKmh - rows[i - 1].speedKmh) > 1e-9)
                              + (std::fabs(rows[i].incline - rows[i - 1].incline) > 1e-9);
            INFO("step " << i);
            CHECK(changes == 1);
            CHECK(rows[i].minutes <= cardio::kMaxMinutes);
        }
    }
}

TEST_CASE("Cardio: the week counts from the base date, two weeks per step", "[cardio]") {
    const cardio::Base b = base();                   // started 28 days ago
    CHECK(cardio::weekOf(b, kToday.addDays(-28)) == 1);
    CHECK(cardio::weekOf(b, kToday.addDays(-22)) == 1);
    CHECK(cardio::weekOf(b, kToday.addDays(-21)) == 2);
    CHECK(cardio::weekOf(b, kToday) == 5);
    CHECK(cardio::weekOf(cardio::Base{}, kToday) == 0);
    CHECK(cardio::stepIndexOf(1) == 0);
    CHECK(cardio::stepIndexOf(2) == 0);
    CHECK(cardio::stepIndexOf(5) == 2);
    CHECK(cardio::stepFor(b, 5).minutes == 35);
    CHECK(cardio::stepFor(b, 30).minutes == 40);     // far past the table: still one rule
}

TEST_CASE("Cardio: a redone talk test changes the pace and keeps the week", "[cardio]") {
    Profile p;
    p.kv["cardio.speedKmh"] = "4.5";
    p.kv["cardio.incline"] = "5";
    p.kv["cardio.baseDate"] = kToday.addDays(-28).toIso();
    const int before = cardio::weekOf(cardio::baseOf(p), kToday);
    // What saving a redo writes: a new speed and test date, the same base date.
    p.kv["cardio.speedKmh"] = "4.2";
    p.kv["cardio.testDate"] = kToday.toIso();
    const cardio::Base b = cardio::baseOf(p);
    CHECK(cardio::weekOf(b, kToday) == before);
    CHECK(cardio::stepFor(b, before).speedKmh == Approx(4.2));
    CHECK(cardio::stepFor(b, before).minutes == 35);
}

TEST_CASE("Cardio: feel and talk-test answers move the speed one step", "[cardio]") {
    const double s = 2.8 * cardio::kMphToKmh;
    CHECK(cardio::adjustForFeel(s, "easy") == Approx(3.0 * cardio::kMphToKmh));
    CHECK(cardio::adjustForFeel(s, "right") == Approx(s));
    CHECK(cardio::adjustForFeel(s, "hard") == Approx(2.6 * cardio::kMphToKmh));
    CHECK(cardio::adjustForTalk(s, "harder") == Approx(3.0 * cardio::kMphToKmh));
    CHECK(cardio::adjustForTalk(s, "right") == Approx(s));
    CHECK(cardio::adjustForTalk(s, "hard") == Approx(2.6 * cardio::kMphToKmh));
    CHECK(cardio::adjustForFeel(0.1, "hard") > 0.0);   // never zero or below
}

TEST_CASE("Cardio: a walk is 5 min easy, the main block, 5 min easy", "[cardio]") {
    const cardio::Walk w = cardio::walkFor(cardio::stepFor(base(), 5), false);
    REQUIRE(w.parts.size() == 3);
    CHECK(w.parts[0].minutes == 5);
    CHECK(w.parts[1].minutes == 35);
    CHECK(w.parts[2].minutes == 5);
    CHECK(w.totalMinutes() == 45);
    CHECK(w.parts[0].speedKmh == Approx(2.3 * cardio::kMphToKmh));   // 0.5 mph slower
    CHECK(w.parts[0].incline == Approx(1));                          // 4 % less
    CHECK(cardio::walkFor(cardio::stepFor(base(2.8, 2), 1), false).parts[0].incline == Approx(0));
}

TEST_CASE("Cardio: elapsed time gives the part and the time left", "[cardio]") {
    const cardio::Walk w = cardio::walkFor(cardio::stepFor(base(), 5), false);
    cardio::Where at = cardio::whereAt(w, 0);
    CHECK(at.part == 0);
    CHECK(at.leftMs == 5 * 60000);
    at = cardio::whereAt(w, 5 * 60000);
    CHECK(at.part == 1);
    CHECK(at.leftMs == 35 * 60000);
    CHECK_FALSE(at.inInterval);
    at = cardio::whereAt(w, 44 * 60000 + 30000);
    CHECK(at.part == 2);
    CHECK(at.leftMs == 30000);
    at = cardio::whereAt(w, 45 * 60000);
    CHECK(at.finished);
    CHECK(at.part == 3);
    CHECK(cardio::whereAt(w, -5).part == 0);
}

TEST_CASE("Cardio: intervals are 6 x (1 min faster + 2 min easy) at the start of the main block", "[cardio]") {
    const cardio::Walk w = cardio::walkFor(cardio::stepFor(base(), 5), true);
    const long long main = 5 * 60000;
    cardio::Where at = cardio::whereAt(w, main + 30000);
    CHECK(at.inInterval);
    CHECK(at.fast);
    CHECK(at.interval == 1);
    CHECK(at.intervalLeftMs == 30000);
    CHECK(cardio::speedAt(w, at) == Approx(3.3 * cardio::kMphToKmh));
    at = cardio::whereAt(w, main + 60000);
    CHECK_FALSE(at.fast);
    CHECK(at.intervalLeftMs == 120000);
    CHECK(cardio::speedAt(w, at) == Approx(2.8 * cardio::kMphToKmh));
    at = cardio::whereAt(w, main + 17 * 60000);
    CHECK(at.interval == 6);
    CHECK_FALSE(at.fast);
    at = cardio::whereAt(w, main + 18 * 60000);
    CHECK_FALSE(at.inInterval);                      // the rest of the main block is steady
    CHECK(at.part == 1);
    CHECK_FALSE(cardio::whereAt(w, 60000).inInterval);   // never in the warm-up
    // A beep is due at each of these borders, and not inside a phase.
    CHECK(cardio::changed(cardio::whereAt(w, main - 1), cardio::whereAt(w, main)));
    CHECK(cardio::changed(cardio::whereAt(w, main + 59999), cardio::whereAt(w, main + 60000)));
    CHECK(cardio::changed(cardio::whereAt(w, main + 179999), cardio::whereAt(w, main + 180000)));
    CHECK_FALSE(cardio::changed(cardio::whereAt(w, main + 1000), cardio::whereAt(w, main + 2000)));
    CHECK(cardio::xpPerMinute(true) == 3);
    CHECK(cardio::xpPerMinute(false) == 2);
}

TEST_CASE("Cardio: the interval walk is due once a week, only after it was accepted", "[cardio]") {
    Log log;
    CHECK_FALSE(cardio::intervalWalkDue(log, kToday));
    log.profile.kv["intervals.on"] = "1";
    CHECK(cardio::intervalWalkDue(log, kToday));
    log.cardio = {walk("a", kToday, "zone2")};
    CHECK(cardio::intervalWalkDue(log, kToday.addDays(1)));
    log.cardio.push_back(walk("b", kToday.addDays(1), "intervals"));
    CHECK_FALSE(cardio::intervalWalkDue(log, kToday.addDays(3)));
    CHECK(cardio::intervalWalkDue(log, kToday.addDays(7)));     // next week again
    CHECK(cardio::walksInWeek(log, kToday.addDays(6)) == 2);
    CHECK(cardio::walksInWeek(log, kToday.addDays(7)) == 0);
    CHECK(cardio::anyWalkSaved(log));
}

TEST_CASE("Cardio: jogging stays out while a weight-bearing joint is limited or flagged", "[cardio]") {
    body::State st;
    CHECK_FALSE(cardio::impactBlocked(st));
    st.joints[static_cast<std::size_t>(Joint::Shoulder)].limited = true;
    st.joints[static_cast<std::size_t>(Joint::Shoulder)].stage = 1;
    CHECK_FALSE(cardio::impactBlocked(st));          // a shoulder doesn't stop jogging
    st.joints[static_cast<std::size_t>(Joint::Knee)].limited = true;
    st.joints[static_cast<std::size_t>(Joint::Knee)].stage = 3;
    CHECK(cardio::impactBlocked(st));
    st.joints[static_cast<std::size_t>(Joint::Knee)].stage = 4;
    CHECK_FALSE(cardio::impactBlocked(st));
    st.joints[static_cast<std::size_t>(Joint::Ankle)].redFlag = true;
    CHECK(cardio::impactBlocked(st));
}

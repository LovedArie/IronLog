// test_date.cpp — Date math. Pure C++, no Qt.

#include "catch.hpp"

#include "core/Date.h"

using namespace ironlog;

namespace {
Date d(int y, int m, int day) { return Date{y, m, day}; }
} // namespace

// ---- Date ------------------------------------------------------------------

TEST_CASE("Date: day numbers round-trip and hit known anchors", "[date]") {
    CHECK(d(1970, 1, 1).toDayNumber() == 0);
    CHECK(d(2000, 3, 1).toDayNumber() == 11017);
    for (long n : {-1000L, -1L, 0L, 59L, 60L, 11016L, 20415L, 30000L})
        CHECK(Date::fromDayNumber(n).toDayNumber() == n);
}

TEST_CASE("Date: leap years and validity", "[date]") {
    CHECK(d(2024, 2, 29).isValid());
    CHECK_FALSE(d(2026, 2, 29).isValid());
    CHECK_FALSE(d(1900, 2, 29).isValid()); // divisible by 100, not 400
    CHECK(d(2000, 2, 29).isValid());       // divisible by 400
    CHECK_FALSE(d(2026, 13, 1).isValid());
    CHECK(d(2026, 2, 28).addDays(1) == d(2026, 3, 1));
}

TEST_CASE("Date: weekday and Monday of week", "[date]") {
    CHECK(d(2026, 11, 23).weekday() == 0); // Monday
    CHECK(d(2026, 11, 29).weekday() == 6); // Sunday
    CHECK(d(2026, 11, 29).mondayOfWeek() == d(2026, 11, 23));
    CHECK(d(2026, 11, 30).mondayOfWeek() == d(2026, 11, 30));
    CHECK(d(2027, 1, 1).mondayOfWeek() == d(2026, 12, 28)); // crosses a year
}

TEST_CASE("Date: ISO text in and out", "[date]") {
    CHECK(d(2026, 3, 7).toIso() == "2026-03-07");
    REQUIRE(Date::fromIso("2026-03-07").has_value());
    CHECK(*Date::fromIso("2026-03-07") == d(2026, 3, 7));
    CHECK_FALSE(Date::fromIso("2026-02-30").has_value()); // impossible date
    CHECK_FALSE(Date::fromIso("2026-3-7").has_value());   // wrong width
    CHECK_FALSE(Date::fromIso("2026/03/07").has_value()); // wrong separator
    CHECK_FALSE(Date::fromIso("").has_value());
}


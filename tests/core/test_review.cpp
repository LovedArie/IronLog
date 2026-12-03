// test_review.cpp — the pre-picked "How was it?" answers (arc42 §8.15).

#include "catch.hpp"

#include "core/Review.h"

using namespace ironlog;

namespace {
review::Inputs inputs(int planned, int onTarget, int prs = 0) {
    review::Inputs in;
    in.plannedSets = planned; in.doneSets = onTarget; in.onTargetSets = onTarget; in.prs = prs;
    return in;
}
} // namespace

TEST_CASE("Review: overall follows the share of planned sets on target", "[review]") {
    CHECK(review::suggest(inputs(10, 9)).review.overall == "good");     // 90 %
    CHECK(review::suggest(inputs(10, 8)).review.overall == "ok");
    CHECK(review::suggest(inputs(10, 6)).review.overall == "ok");       // 60 %
    CHECK(review::suggest(inputs(10, 5)).review.overall == "rough");
    CHECK(review::suggest(inputs(0, 0)).review.overall == "ok");        // nothing planned
}

TEST_CASE("Review: any personal record pre-picks great", "[review]") {
    const auto s = review::suggest(inputs(10, 7, 1));
    CHECK(s.review.overall == "great");
    CHECK_FALSE(s.whyOverall.empty());
}

TEST_CASE("Review: energy is low when cramming or in an exams pause, else last time's", "[review]") {
    review::Inputs in = inputs(10, 10);
    CHECK(review::suggest(in).review.energy == "normal");
    in.lastEnergy = "high";
    CHECK(review::suggest(in).review.energy == "high");
    in.cramming = true;
    CHECK(review::suggest(in).review.energy == "low");
    in.cramming = false; in.examsPause = true;
    CHECK(review::suggest(in).review.energy == "low");
}

TEST_CASE("Review: pain is never pre-picked", "[review]") {
    for (int on = 0; on <= 10; ++on)
        for (int prs = 0; prs <= 1; ++prs)
            CHECK(review::suggest(inputs(10, on, prs)).review.joints == "fine");
}

TEST_CASE("Review: prefilled records which suggestions the user kept", "[review]") {
    const auto s = review::suggest(inputs(10, 10));
    CHECK(review::keptSuggestions(s, "good", "normal", "fine").size() == 3);
    const auto kept = review::keptSuggestions(s, "great", "normal", "pain");
    REQUIRE(kept.size() == 1);
    CHECK(kept[0] == "energy");
}

TEST_CASE("Review: last energy and exams pause come from the log", "[review]") {
    const Date today{2026, 11, 23};
    Log log;
    CHECK(review::lastEnergy(log).empty());
    SessionReview a; a.id = "a"; a.date = today.addDays(-3); a.energy = "low";
    SessionReview b; b.id = "b"; b.date = today.addDays(-1); b.energy = "high";
    SessionReview c; c.id = "c"; c.date = today; c.energy = "normal"; c.deleted = true;
    log.reviews = {b, a, c};
    CHECK(review::lastEnergy(log) == "high");

    CHECK_FALSE(review::examsPauseOn(log, today));
    PausePeriod p; p.id = "p"; p.start = today.addDays(-2); p.end = today.addDays(5); p.reason = "travel";
    log.pauses = {p};
    CHECK_FALSE(review::examsPauseOn(log, today));
    log.pauses[0].reason = "exams";
    CHECK(review::examsPauseOn(log, today));
    CHECK_FALSE(review::examsPauseOn(log, today.addDays(6)));
}

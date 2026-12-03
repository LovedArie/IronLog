// test_ladders.cpp — every joint has a 4-stage ladder in data/ladders/.

#include "catch.hpp"

#include "services/Ladders.h"

using namespace ironlog;

TEST_CASE("Ladders: all 7 joints have a text for each of the 4 stages", "[ladders]") {
    const Ladders ladders = Ladders::load(QStringLiteral(IRONLOG_SOURCE_DIR "/data"));
    CHECK(ladders.loaded() == kJointCount);
    for (int j = 0; j < kJointCount; ++j)
        for (int stage = 1; stage <= 4; ++stage) {
            INFO(toString(static_cast<Joint>(j)) << " stage " << stage);
            CHECK_FALSE(ladders.text(static_cast<Joint>(j), stage).isEmpty());
        }
    CHECK(ladders.text(Joint::Knee, 2).contains("reverse lunge"));
    CHECK(ladders.text(Joint::Knee, 0).isEmpty());
    CHECK_FALSE(ladders.unlocks(Joint::Knee, 1).isEmpty());
    CHECK(ladders.unlocks(Joint::Knee, 4).isEmpty());
}

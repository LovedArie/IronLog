// test_coachdata.cpp — the sport profiles and prehab blocks load and only
// name things that exist in the catalog.

#include "catch.hpp"

#include "core/Stretching.h"
#include "services/CoachData.h"
#include "services/LogJson.h"

using namespace ironlog;

namespace {
const QString kDir = QStringLiteral(IRONLOG_SOURCE_DIR "/data");
}

TEST_CASE("CoachData: sport profiles load; badminton is written in full", "[coachdata]") {
    const CoachData data = CoachData::load(kDir);
    Catalog c;
    REQUIRE(loadCatalog(c, kDir));
    REQUIRE(data.sports().size() == 5);
    CHECK(data.sports().front().id == "badminton");   // the list follows "order"
    CHECK(data.sports().back().id == "climbing");
    for (const char* id : {"badminton", "running", "soccer", "basketball", "climbing"}) {
        INFO(id);
        const SportProfile* p = data.sport(id);
        REQUIRE(p);
        CHECK_FALSE(p->name.empty());
        CHECK(p->warmup.size() == 4);              // R, A, M, P
        for (const std::string& ex : p->warmup) {
            REQUIRE(c.exercise(ex));
            CHECK(c.exercise(ex)->pattern == "warmup");   // moving drills, never a static hold (P8)
        }
        CHECK_FALSE(p->areas.empty());
        CHECK_FALSE(p->weakSpots.empty());
    }
    CHECK(data.sport("badminton")->weakSpots.size() == 5);
    CHECK(data.sport("chess") == nullptr);
}

TEST_CASE("CoachData: prehab blocks load and use catalog exercises", "[coachdata]") {
    const CoachData data = CoachData::load(kDir);
    Catalog c;
    REQUIRE(loadCatalog(c, kDir));
    CHECK(data.prehab().weeklyTarget == 3);
    REQUIRE(data.prehab().blocks.size() >= 8);
    for (const prehab::BlockDef& b : data.prehab().blocks) {
        INFO(b.id);
        CHECK(b.joint.empty() != b.sport.empty());           // a joint block or a sport block
        CHECK(b.minutes >= 10);
        CHECK(b.minutes <= 12);
        if (!b.joint.empty()) {
            Joint j;
            CHECK(jointFromString(b.joint, j));
        } else {
            CHECK(data.sport(b.sport) != nullptr);
        }
        for (const prehab::Item& item : b.items) {
            INFO(item.exerciseId);
            const Exercise* e = c.exercise(item.exerciseId);
            REQUIRE(e);
            CHECK((item.reps > 0) != (item.seconds > 0));
            CHECK((e->kind == "hold") == (item.seconds > 0));
        }
    }
}

TEST_CASE("CoachData: the knee stage-1 block is the one from the plan", "[coachdata]") {
    const CoachData data = CoachData::load(kDir);
    Catalog c;
    REQUIRE(loadCatalog(c, kDir));
    Log log;
    Limitation knee;
    knee.id = "k"; knee.joint = Joint::Knee; knee.stage = 1; knee.updatedAt = 1;
    log.limitations.push_back(knee);
    const prehab::Block b = prehab::buildBlock(body::currentState(log, Date{2026, 11, 23}), "badminton", c, data.prehab());
    REQUIRE(b.valid);
    CHECK(b.title == "Knee stability · stage 1");
    REQUIRE(b.items.size() == 4);
    CHECK(b.items[0].exerciseId == "slbal");
    CHECK(b.items[0].seconds == 30);
    CHECK(b.items[1].exerciseId == "stepdown");
    CHECK(b.items[1].reps == 8);
    CHECK(b.items[2].exerciseId == "sideplank");
    CHECK(b.items[3].exerciseId == "birddog");
}

TEST_CASE("CoachData: the real routines take about 12 minutes", "[coachdata]") {
    Catalog c;
    REQUIRE(loadCatalog(c, kDir));
    const Profile p;
    const int morning = stretching::routineMinutes(c, p, c.routine("morning")->stretchIds);
    CHECK(morning >= 11);
    CHECK(morning <= 13);
}

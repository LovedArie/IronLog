// test_csv.cpp — the CSV export (F4, UI spec AC-5). Pure C++.

#include "catch.hpp"

#include "core/Csv.h"
#include "core/SampleData.h"

using namespace ironlog;

namespace {

const Date kDay{2026, 11, 22};

Catalog smallCatalog() {
    Catalog c;
    Exercise e;
    e.id = "goblet"; e.name = "Goblet squat";
    c.exercises.push_back(e);
    return c;
}

StrengthSet set(const char* id, int minute, double weight, int reps) {
    StrengthSet s;
    s.id = id; s.date = kDay; s.minute = minute; s.sessionId = "s1"; s.exerciseId = "goblet";
    s.weight = weight; s.unit = Unit::Lb; s.reps = reps;
    return s;
}

} // namespace

TEST_CASE("Csv: cells are quoted only when they need it", "[csv]") {
    CHECK(csv::cell("plain") == "plain");
    CHECK(csv::cell("a,b") == "\"a,b\"");
    CHECK(csv::cell("say \"hi\"") == "\"say \"\"hi\"\"\"");
    CHECK(csv::cell("two\nlines") == "\"two\nlines\"");
    CHECK(csv::timeOf(18 * 60 + 4) == "18:04");
    CHECK(csv::number(25) == "25");
    CHECK(csv::number(102.5) == "102.5");
    CHECK(csv::number(0) == "0");
}

TEST_CASE("Csv: the sets file matches the spec's format", "[csv]") {
    Log log;
    StrengthSet a = set("a", 18 * 60 + 4, 25, 10);
    a.rir = 2;
    StrengthSet b = set("b", 18 * 60 + 7, 25, 9);
    b.note = "slow, felt good";
    log.sets = {b, a};   // out of order on purpose
    const csv::File f = csv::sets(log, smallCatalog());
    CHECK(f.name == "sets.csv");
    CHECK(f.rows == 2);
    CHECK(f.text ==
          "date,time,exercise,set,weight,unit,reps,rir,note,seconds,type\n"
          "2026-11-22,18:04,Goblet squat,1,25,lb,10,2,,,working\n"
          "2026-11-22,18:07,Goblet squat,2,25,lb,9,,\"slow, felt good\",,working\n");
}

TEST_CASE("Csv: timed sets carry seconds and empty reps; unknown exercises keep their id", "[csv]") {
    Log log;
    StrengthSet s = set("a", 600, 0, 0);
    s.seconds = 30; s.exerciseId = "mystery";
    log.sets = {s};
    const csv::File f = csv::sets(log, smallCatalog());
    CHECK(f.text.find("2026-11-22,10:00,mystery,1,0,lb,,,,30,working\n") != std::string::npos);
}

TEST_CASE("Csv: deleted records are left out", "[csv]") {
    Log log;
    StrengthSet gone = set("a", 600, 25, 10);
    gone.deleted = true;
    log.sets = {gone, set("b", 603, 25, 10)};
    CardioEntry c;
    c.id = "c"; c.date = kDay; c.minutes = 30; c.deleted = true;
    log.cardio = {c};
    CHECK(csv::sets(log, smallCatalog()).rows == 1);
    CHECK(csv::cardio(log).rows == 0);
    CHECK(csv::cardio(log).text == "date,time,kind,minutes,speed_kmh,incline_percent,zone,feel\n");
}

TEST_CASE("Csv: photos and limitation notes never leave through the export", "[csv]") {
    Log log = makeSampleLog(Date{2026, 11, 23});
    ProgressPhoto p;
    p.id = "p"; p.date = kDay; p.pose = "front"; p.fileRef = "SECRET-PHOTO.jpg"; p.previewRef = "SECRET-PREVIEW.jpg";
    log.photos = {p};
    log.limitations.front().note = "SECRET-NOTE";
    const auto files = csv::exportAll(log, smallCatalog());
    REQUIRE(files.size() == 7);
    for (const csv::File& f : files) {
        INFO(f.name);
        CHECK(f.text.find("SECRET") == std::string::npos);
        CHECK(f.name.find("photo") == std::string::npos);
        CHECK(f.text.back() == '\n');
    }
    CHECK(files[0].rows > 150);
}

TEST_CASE("Csv: every record type has its own file", "[csv]") {
    const Log log = makeSampleLog(Date{2026, 11, 23});
    const auto files = csv::exportAll(log, smallCatalog());
    std::vector<std::string> names;
    for (const csv::File& f : files) names.push_back(f.name);
    CHECK(names == std::vector<std::string>{"sets.csv", "cardio.csv", "stretching.csv", "body-check-ins.csv",
                                            "pain-reports.csv", "sessions.csv", "goal-tests.csv"});
    CHECK(files[1].rows == static_cast<int>(log.cardio.size()));
    CHECK(files[3].text.find("2026-11-22,179,lb,84.2\n") != std::string::npos);
}

// test_rulebook.cpp — the rule files in data/rules load, and give the sample
// user the offers the UI spec shows (CP-1).

#include "catch.hpp"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include "core/Cardio.h"
#include "core/SampleData.h"
#include "services/LogJson.h"
#include "services/RuleBook.h"

using namespace ironlog;

namespace {

const Date kToday{2026, 11, 23};
const QString kDataDir = QStringLiteral(IRONLOG_SOURCE_DIR "/data");

Catalog catalog() {
    Catalog c;
    QString error;
    REQUIRE(loadCatalog(c, kDataDir, QStringLiteral(IRONLOG_SOURCE_DIR "/assets/exercises/exercises.json"), &error));
    return c;
}

} // namespace

TEST_CASE("Rule files: every gate, trigger and goal test loads without a mistake", "[rules]") {
    QStringList errors;
    const rules::RuleSet set = RuleBook::load(kDataDir, &errors);
    INFO(errors.join("\n").toStdString());
    CHECK(errors.isEmpty());
    CHECK(set.gates.size() == 5);
    CHECK(set.triggers.size() == 5);
    CHECK(set.tests.size() == 3);
    CHECK(set.testEveryDays == 28);
    CHECK(set.notNowDays == 7);
    for (const char* id : {"intervals", "reverse-lunge", "knee-stability-2", "jogging", "phase-2"}) CHECK(set.gate(id));
    for (const char* id : {"intervals", "lighter-week", "split", "jogging", "knee-stability-2"}) CHECK(set.trigger(id));
    for (const rules::Trigger& t : set.triggers) {
        INFO(t.id);
        CHECK_FALSE(t.title.empty());
        CHECK_FALSE(t.text.empty());
        CHECK_FALSE(t.why.empty());       // every offer can answer "Why?"
        CHECK_FALSE(t.effects.empty());   // a yes always changes something
    }
    REQUIRE(set.test("balance"));
    CHECK(set.test("balance")->recordIds() == std::vector<std::string>{"balance-right", "balance-left"});
    CHECK(set.test("gassed")->recordIds() == std::vector<std::string>{"gassed"});
    CHECK(set.test("reach")->lowerIsBetter);
}

TEST_CASE("Rule files: an exercise a gate unlocks is in the catalog", "[rules]") {
    const Catalog c = catalog();
    const rules::RuleSet set = RuleBook::load(kDataDir);
    for (const rules::Gate& g : set.gates) {
        if (g.kind != "exercise") continue;
        INFO(g.id);
        CHECK(c.exercise(g.target));
    }
}

TEST_CASE("Rule files: the sample user is offered intervals first, then the goal tests", "[rules]") {
    const Catalog c = catalog();
    const rules::RuleSet set = RuleBook::load(kDataDir);
    Log log = makeSampleLog(kToday);

    rules::Result r = rules::evaluate(log, log.profile, c, set, kToday);
    CHECK(r.passed("intervals"));
    CHECK_FALSE(r.passed("jogging"));          // the knee keeps impact out
    CHECK_FALSE(r.passed("reverse-lunge"));    // a twinge 11 days ago
    REQUIRE(r.offers.size() == 2);
    CHECK(r.offers[0].id == "intervals");
    CHECK(r.offers[1].tests);
    CHECK(r.testsDue == std::vector<std::string>{"balance", "reach", "gassed"});
    CHECK(r.offers[1].title == "3 tests \xC2\xB7 about 10 min");

    // "Add it": the view model writes the effect and the answer.
    log.profile.kv["intervals.on"] = "1";
    r = rules::evaluate(log, log.profile, c, set, kToday);
    REQUIRE(r.offers.size() == 1);
    CHECK(r.offers[0].tests);
    CHECK(cardio::intervalWalkDue(log, kToday));
}

TEST_CASE("Rule files: a rule with a mistake is left out and named", "[rules]") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    REQUIRE(QDir(dir.path()).mkpath("rules"));
    const auto write = [&](const char* name, const QByteArray& bytes) {
        QFile f(dir.path() + "/rules/" + name);
        REQUIRE(f.open(QIODevice::WriteOnly));
        f.write(bytes);
    };
    write("gates.json", R"({"gates": [
        {"id": "good", "when": ["cardio.week >= 5"]},
        {"id": "typo", "when": ["cardio.weak >= 5"]},
        {"id": "loop", "when": ["gate:good == 1"]},
        {"id": "empty", "when": []}]})");
    write("triggers.json", R"({"triggers": [
        {"id": "ok", "title": "t", "when": ["gate:good == 1"]},
        {"id": "ghost", "when": ["gate:nowhere == 1"]},
        {"id": "script", "when": ["cardio.week >= 5 or 1 == 1"]}]})");
    write("goal-tests.json", R"({"tests": [
        {"id": "a", "input": "timer"},
        {"id": "b", "input": "dance"},
        {"id": "c", "input": "choice"}]})");

    QStringList errors;
    const rules::RuleSet set = RuleBook::load(dir.path(), &errors);
    CHECK(set.gates.size() == 1);
    CHECK(set.triggers.size() == 1);
    CHECK(set.tests.size() == 1);
    CHECK(errors.size() == 7);
    CHECK(errors.join("\n").contains("cardio.weak"));

    // A missing folder gives an empty rule set and says so; it never crashes.
    QStringList missing;
    const rules::RuleSet none = RuleBook::load(dir.path() + "/nowhere", &missing);
    CHECK(none.triggers.empty());
    CHECK(missing.size() == 3);
}

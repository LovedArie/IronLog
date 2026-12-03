// test_store.cpp — JSON round-trip, v1 migration, atomic store, controller.
// Qt Core/Gui only (no window), so these run headless.

#include "catch.hpp"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include "core/SampleData.h"
#include "services/Controller.h"
#include "services/LogJson.h"
#include "services/Store.h"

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

void writeFile(const QString& path, const QByteArray& bytes) {
    QFile f(path);
    REQUIRE(f.open(QIODevice::WriteOnly));
    f.write(bytes);
}

} // namespace

TEST_CASE("Catalog: the data files load and are consistent", "[catalog]") {
    const Catalog c = catalog();
    CHECK(c.exercises.size() >= 30);
    CHECK(c.stretches.size() == 24);
    REQUIRE(c.routine("morning"));
    CHECK(c.routine("morning")->stretchIds.size() == 12);
    for (const std::string& id : c.routine("morning")->stretchIds) CHECK(c.stretch(id) != nullptr);
    for (const Exercise& e : c.exercises) {
        INFO(e.id);
        CHECK((e.kind == "reps" || e.kind == "hold"));
        CHECK(e.cues.size() == 3);
        for (const std::string& alt : e.alts) CHECK(c.exercise(alt) != nullptr);
        if (e.kind == "hold") CHECK(e.seconds > 0);
        else CHECK(e.repsLow <= e.repsHigh);
    }
    REQUIRE(c.exercise("boxsquat"));
    CHECK(c.exercise("boxsquat")->hasPicture);
    CHECK(c.exercise("boxsquat")->stressOn(Joint::Knee) == 1);
    CHECK(c.exercise("revlunge")->kneeling);
}

TEST_CASE("LogJson: save then load gives back the same log", "[json]") {
    const Catalog c = catalog();
    const Log original = makeSampleLog(kToday);
    const QByteArray bytes = logToJson(original);
    const ParseResult parsed = logFromJson(bytes, c);
    REQUIRE(parsed.status == ParseResult::Status::Ok);
    CHECK(parsed.skippedItems == 0);
    CHECK_FALSE(parsed.migratedFromV1);
    // Writing the loaded log again gives byte-identical JSON: nothing was lost.
    CHECK(logToJson(parsed.log) == bytes);
    CHECK(parsed.log.sets.size() == original.sets.size());
    CHECK(parsed.log.profile.equipment.at("home").dumbbells.size() == 5);
}

TEST_CASE("LogJson: strict about the file, tolerant about items", "[json]") {
    const Catalog c = catalog();
    CHECK(logFromJson("not json", c).status == ParseResult::Status::Unreadable);
    CHECK(logFromJson("{}", c).status == ParseResult::Status::Unreadable);
    CHECK(logFromJson(R"({"schemaVersion": 99})", c).status == ParseResult::Status::Unreadable);
    const ParseResult p = logFromJson(R"({"schemaVersion": 2, "sets": [
        {"id": "a", "date": "2026-11-20", "exercise": "dbbench", "weight": 20, "unit": "lb", "reps": 8},
        {"id": "b", "date": "nonsense", "exercise": "dbbench", "weight": 20, "unit": "lb", "reps": 8},
        {"id": "c", "date": "2026-11-20", "exercise": "dbbench", "weight": 20, "unit": "lb"},
        {"id": "a", "date": "2026-11-21", "exercise": "dbbench", "weight": 20, "unit": "lb", "reps": 8}
    ]})", c);
    REQUIRE(p.status == ParseResult::Status::Ok);
    CHECK(p.log.sets.size() == 1);
    CHECK(p.skippedItems == 3);   // bad date, no reps, duplicate id
}

TEST_CASE("LogJson: a v1 file is migrated (ids, exercise ids, kg)", "[json]") {
    const Catalog c = catalog();
    const ParseResult p = logFromJson(R"({"schemaVersion": 1,
        "exercises": [{"name": "Bench Press", "muscle": "Chest"}],
        "workouts": [{"date": "2026-11-20", "sets": [
            {"exercise": "Push-up", "kg": 0, "reps": 12},
            {"exercise": "Bench Press", "kg": 102.5, "reps": 5},
            {"exercise": "Bench Press", "kg": -1, "reps": 5}]}]})", c);
    REQUIRE(p.status == ParseResult::Status::Ok);
    CHECK(p.migratedFromV1);
    REQUIRE(p.log.sets.size() == 2);
    CHECK(p.skippedItems == 1);
    CHECK(p.log.sets[0].exerciseId == "pushup");        // matched by name
    CHECK(p.log.sets[1].exerciseId == "benchpress");    // unknown → a slug
    CHECK(p.log.sets[1].unit == Unit::Kg);
    CHECK(p.log.sets[1].weight == Approx(102.5));
    CHECK_FALSE(p.log.sets[0].id.empty());
    REQUIRE(p.log.sessions.size() == 1);
    CHECK(p.log.sets[0].sessionId == p.log.sessions[0].id);
}

TEST_CASE("Store: daily backups rotate, keeping 7", "[store]") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const Store store(dir.filePath("ironlog.json"));
    REQUIRE(store.save(makeSampleLog(kToday)));
    for (int i = 0; i < 10; ++i) CHECK(store.backupDaily(kToday.addDays(i)));
    CHECK(store.backupDaily(kToday.addDays(9)));   // same day twice: still one
    const auto backups = store.backups();
    REQUIRE(backups.size() == Store::kBackupsKept);
    CHECK(backups.first().date == kToday.addDays(9));
    CHECK(backups.last().date == kToday.addDays(3));
}

TEST_CASE("Controller: an unreadable file is moved aside, never overwritten", "[controller]") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString path = dir.filePath("ironlog.json");
    writeFile(path, "{ this is not json");
    Controller c(path, kDataDir);
    REQUIRE(c.open());
    CHECK_FALSE(c.notice().isEmpty());
    CHECK(c.log().sets.empty());
    const QStringList kept = QDir(dir.path()).entryList({"ironlog.json.unreadable-*"});
    REQUIRE(kept.size() == 1);
    QFile f(dir.filePath(kept.first()));
    REQUIRE(f.open(QIODevice::ReadOnly));
    CHECK(f.readAll() == "{ this is not json");
}

TEST_CASE("Controller: a v1 file is migrated and the original kept as a copy", "[controller]") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString path = dir.filePath("ironlog.json");
    const QByteArray v1 = R"({"schemaVersion": 1, "workouts": [{"date": "2026-11-20",
        "sets": [{"exercise": "Push-up", "kg": 0, "reps": 12}]}]})";
    writeFile(path, v1);
    Controller c(path, kDataDir);
    REQUIRE(c.open());
    CHECK(c.log().sets.size() == 1);
    QFile copy(dir.filePath("ironlog.v1.json"));
    REQUIRE(copy.open(QIODevice::ReadOnly));
    CHECK(copy.readAll() == v1);
    // The main file is now schema 2 and loads without migrating again.
    Controller again(path, kDataDir);
    REQUIRE(again.open());
    CHECK(again.log().sets.size() == 1);
    CHECK(again.notice().isEmpty());
}

TEST_CASE("Controller: every change saves, fired and can be undone", "[controller]") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString path = dir.filePath("ironlog.json");
    Controller c(path, kDataDir);
    REQUIRE(c.open());
    c.setToday(kToday);
    int fired = 0;
    QObject::connect(&c, &Controller::logChanged, [&] { ++fired; });

    c.change("Add set", [&](Log& log) {
        StrengthSet s;
        s.date = c.today(); s.exerciseId = "dbbench"; s.weight = 20; s.reps = 8;
        log.sets.push_back(c.stamped(s));
    });
    CHECK(fired == 1);
    REQUIRE(c.log().sets.size() == 1);
    CHECK_FALSE(c.log().sets[0].id.empty());
    CHECK(c.log().sets[0].updatedAt > 0);

    // It is on disk.
    Controller other(path, kDataDir);
    REQUIRE(other.open());
    CHECK(other.log().sets.size() == 1);
    Controller::instance();   // `other` is now the instance; `c` still works on its own

    REQUIRE(c.undoStack()->canUndo());
    CHECK(c.undoStack()->undoText() == "Add set");
    // Undo is a NEW edit (ADR-034): the set stays as a tombstone, so the
    // delete also reaches every other device on the next sync.
    const long long added = c.log().sets[0].updatedAt;
    c.undoStack()->undo();
    REQUIRE(c.log().sets.size() == 1);
    CHECK(c.log().sets[0].deleted);
    CHECK(c.log().sets[0].updatedAt > added);
    CHECK(fired == 2);
    c.undoStack()->redo();
    REQUIRE(c.log().sets.size() == 1);
    CHECK_FALSE(c.log().sets[0].deleted);
}

TEST_CASE("Controller: edited() fires for local edits, not for a sync result", "[controller][sync]") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    Controller c(dir.filePath("ironlog.json"), kDataDir);
    REQUIRE(c.open());
    int edits = 0, changes = 0;
    QObject::connect(&c, &Controller::edited, [&] { ++edits; });
    QObject::connect(&c, &Controller::logChanged, [&] { ++changes; });

    c.change("Add set", [&](Log& log) {
        StrengthSet s; s.date = kToday; s.exerciseId = "dbbench"; s.weight = 20; s.reps = 8;
        log.sets.push_back(s);   // no stamped(): the controller stamps it anyway
    });
    CHECK(edits == 1);
    REQUIRE(c.log().sets.size() == 1);
    CHECK_FALSE(c.log().sets[0].id.empty());
    CHECK(c.log().sets[0].updatedAt > 0);

    Log merged = c.log();
    StrengthSet other; other.id = "from-phone"; other.updatedAt = 5; other.date = kToday;
    other.exerciseId = "dbrow"; other.weight = 20; other.reps = 10;
    merged.sets.push_back(other);
    c.applySynced(merged);
    CHECK(edits == 1);                                  // not an edit…
    CHECK(changes == 2);                                // …but the screens reload
    CHECK(c.log().sets.back().updatedAt == 5);          // stamps kept as they came
    CHECK(c.undoStack()->count() == 1);                 // and nothing to undo

    // Undoing the local add leaves the phone's set alone.
    c.undoStack()->undo();
    CHECK(edits == 2);
    CHECK(c.log().sets.size() == 2);
    CHECK(c.log().sets[0].deleted);
    CHECK_FALSE(c.log().sets[1].deleted);
}

TEST_CASE("Controller: restoring an older log is a new edit (extras become tombstones)", "[controller][sync]") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    Controller c(dir.filePath("ironlog.json"), kDataDir);
    REQUIRE(c.open());
    c.change("Add set", [&](Log& log) {
        StrengthSet s; s.date = kToday; s.exerciseId = "dbbench"; s.weight = 20; s.reps = 8;
        log.sets.push_back(s);
    });
    const Log backup = c.log();
    c.change("Add set", [&](Log& log) {
        StrengthSet s; s.date = kToday; s.exerciseId = "dbrow"; s.weight = 20; s.reps = 8;
        log.sets.push_back(s);
    });
    c.replaceLog("Restore backup", backup);
    REQUIRE(c.log().sets.size() == 2);
    CHECK_FALSE(c.log().sets[0].deleted);
    CHECK(c.log().sets[1].deleted);
}

#include "services/Programs.h"

TEST_CASE("Programs: the four goal programs load", "[programs]") {
    const Programs programs = Programs::load(kDataDir);
    REQUIRE(programs.all().size() == 4);
    for (const char* id : {"badminton", "lean-upper", "lean-lower", "general"}) {
        INFO(id);
        const Program* p = programs.find(id);
        REQUIRE(p);
        CHECK(p->count("strength") >= 2);
        CHECK(p->slotPatterns.count("A") == 1);
        CHECK(p->slotPatterns.count("B") == 1);
        CHECK(p->defaultTarget.low < p->defaultTarget.high);
    }
    CHECK(programs.find("badminton")->targetFor("quads").low == 10);
    CHECK(programs.find("badminton")->targetFor("lats").low == 8);
    Log log;
    log.profile.goalProgram = "nope";
    CHECK(programs.of(log).id == "general");
}

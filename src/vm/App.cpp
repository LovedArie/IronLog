#include "vm/App.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QSet>
#include <algorithm>
#include <cmath>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

#include "core/SampleData.h"
#include "services/Persist.h"
#include "services/QtConvert.h"
#include "vm/Prefs.h"

using namespace ironlog;

namespace {

// Web build: the pictures are plain files next to index.html, fetched by URL
// when a screen shows one. A URL can't be asked "do you exist?", so the build
// puts the list of file names into the app (CMakeLists, if(EMSCRIPTEN)).
const QSet<QString>& webPictures() {
    static const QSet<QString> names = [] {
        QSet<QString> out;
        QFile list(QStringLiteral(":/assets/exercises/pictures.txt"));
        if (list.open(QIODevice::ReadOnly))
            for (const QByteArray& line : list.readAll().split('\n'))
                if (!line.trimmed().isEmpty()) out.insert(QString::fromUtf8(line.trimmed()));
        return out;
    }();
    return names;
}

// Where the pictures are: inside the executable (phones, releases), next to
// it (a deployed zip), in the source tree (developer builds), or on the web
// server (the web build).
QString assetRoot() {
#ifdef IRONLOG_BUNDLED_ASSETS
    return QStringLiteral(":/assets");
#else
    static const QString root = [] {
        if (!webPictures().isEmpty()) return persist::webBase() + "assets";
        const QString beside = QCoreApplication::applicationDirPath() + "/assets";
        if (QFileInfo::exists(beside + "/exercises")) return beside;
        return QStringLiteral(IRONLOG_SOURCE_DIR "/assets");
    }();
    return root;
#endif
}

QUrl urlOf(const QString& path) {
    if (path.isEmpty()) return {};
    if (path.startsWith(":/")) return QUrl("qrc" + path);
    if (path.startsWith("http")) return QUrl(path);
    return QUrl::fromLocalFile(path);
}

} // namespace

App::App(QObject* parent) : QObject(parent), m_c(Controller::instance()) {
    Q_ASSERT(m_c);
    connect(m_c, &Controller::logChanged, this, [this] { ++m_rev; emit revChanged(); });
    connect(m_c->undoStack(), &QUndoStack::indexChanged, this, &App::undoChanged);
    // Pictures follow the man/woman setting.
    connect(Prefs::instance(), &Prefs::changed, this, [this] { ++m_rev; emit revChanged(); });
}

App* App::create(QQmlEngine*, QJSEngine*) { return new App; }

QString App::today() const { return isoOf(m_c->today()); }
QString App::todayLabel() const { return ironlog::dayMonthLabel(m_c->today()); }
bool App::gameOn() const { return ironlog::gameOn(m_c->log()); }
bool App::onboarded() const { return m_c->log().profile.onboarded; }
QString App::units() const { return toString(m_c->log().profile.units); }
QString App::bodyUnits() const { return toString(ironlog::bodyUnit(m_c->log().profile)); }
bool App::canUndo() const { return m_c->undoStack()->canUndo(); }
bool App::canRedo() const { return m_c->undoStack()->canRedo(); }
QString App::undoText() const { return m_c->undoStack()->undoText(); }
QString App::version() const { return QStringLiteral(IRONLOG_VERSION); }
QString App::dataPath() const { return QDir::toNativeSeparators(m_c->store().path()); }
QString App::notice() const { return m_c->notice(); }
void App::undo() { m_c->undoStack()->undo(); }
void App::redo() { m_c->undoStack()->redo(); }

bool App::hasMultimedia() const {
#ifdef IRONLOG_HAS_MULTIMEDIA
    return true;
#else
    return false;
#endif
}

void App::setGameOn(bool on) {
    if (on == gameOn()) return;
    m_c->changeQuietly([&](Log& log) {
        GameModeChange g;
        g.date = m_c->today();
        g.on = on;
        log.gameModes.push_back(m_c->stamped(g));
    });
}

void App::setUnits(const QString& u) {
    Unit unit;
    if (!unitFromString(u.toStdString(), unit) || unit == m_c->log().profile.units) return;
    m_c->changeQuietly([&](Log& log) {
        log.profile.units = unit;
        log.profile.updatedAt = m_c->nowMs();
    });
}

void App::setBodyUnits(const QString& u) {
    Unit unit;
    if (!unitFromString(u.toStdString(), unit) || unit == ironlog::bodyUnit(m_c->log().profile)) return;
    m_c->changeQuietly([&](Log& log) {
        // Stored only while it differs, so one "Units" switch moves both until then.
        if (unit == log.profile.units) log.profile.kv.erase("units.body");
        else log.profile.kv["units.body"] = toString(unit);
        log.profile.updatedAt = m_c->nowMs();
    });
}

double App::inUserUnit(double weight, const QString& unit) const {
    Unit from = Unit::Lb;
    unitFromString(unit.toStdString(), from);
    const Unit to = m_c->log().profile.units;
    if (from == to) return weight;
    const double v = fromKg(toKg(weight, from), to);
    return std::round(v * 2.0) / 2.0;   // nearest 0.5
}

QString App::fmtWeight(double weight, const QString& unit) const {
    if (weight <= 0.0) return QStringLiteral("body");
    const double v = inUserUnit(weight, unit);
    return QStringLiteral("%1 %2").arg(QString::number(v, 'g', 5), units());
}

QString App::fmtSpeed(double kmh) const {
    if (units() == "kg") return QStringLiteral("%1 km/h").arg(kmh, 0, 'f', 1);
    return QStringLiteral("%1 mph").arg(kmh / 1.609344, 0, 'f', 1);
}

QString App::fmtTime(int seconds) const {
    seconds = std::max(0, seconds);
    return QStringLiteral("%1:%2").arg(seconds / 60).arg(seconds % 60, 2, 10, QLatin1Char('0'));
}

QString App::dayLabel(const QString& iso) const { return ironlog::dayLabel(dateOf(iso)); }
QString App::dayMonthLabel(const QString& iso) const { return ironlog::dayMonthLabel(dateOf(iso)); }
QString App::addDays(const QString& iso, int n) const { return isoOf(dateOf(iso).addDays(n)); }
int App::daysBetween(const QString& fromIso, const QString& toIso) const {
    return static_cast<int>(dateOf(toIso).toDayNumber() - dateOf(fromIso).toDayNumber());
}

QVariantMap App::exercise(const QString& id) const {
    const Exercise* e = m_c->catalog().exercise(id.toStdString());
    if (!e) return {{"id", id}, {"name", id}, {"kind", "reps"}, {"cues", QStringList()},
                    {"form", QVariantList()}, {"feel", QStringList()}, {"notFeel", QVariantList()},
                    {"main", QStringList()}, {"helpers", QStringList()}};
    QStringList main, helpers;
    for (const std::string& m : e->mainMuscles) main << toQt(muscleName(m));
    for (const std::string& m : e->helperMuscles) helpers << toQt(muscleName(m));
    QVariantList form;
    for (const FormPoint& p : e->form)
        form << QVariantMap{{"part", toQt(p.part)}, {"text", toQt(p.text)}, {"avoid", toQt(p.avoid)},
                            {"x", p.x}, {"y", p.y}, {"xWoman", p.xWoman}, {"yWoman", p.yWoman}};
    QVariantList notFeel;
    for (const FeelWarning& w : e->notFeel) notFeel << QVariantMap{{"what", toQt(w.what)}, {"fix", toQt(w.fix)}};
    return {
        {"id", id}, {"name", toQt(e->name)}, {"kind", toQt(e->kind)}, {"pattern", toQt(e->pattern)},
        {"form", form}, {"feel", toQt(e->feel)}, {"notFeel", notFeel},
        {"skill", toString(e->skill)}, {"compound", e->compound}, {"sets", e->sets},
        {"repsLow", e->repsLow}, {"repsHigh", e->repsHigh}, {"seconds", e->seconds},
        {"main", main}, {"helpers", helpers}, {"cues", toQt(e->cues)}, {"why", toQt(e->why)},
        {"kneeling", e->kneeling}, {"hasPicture", e->hasPicture}, {"hasDiagram", e->hasDiagram},
    };
}

QString App::exerciseName(const QString& id) const { return toQt(m_c->catalog().exerciseName(id.toStdString())); }

QVariantList App::exercises() const {
    std::vector<const Exercise*> all;
    for (const Exercise& e : m_c->catalog().exercises) all.push_back(&e);
    std::sort(all.begin(), all.end(), [](const Exercise* a, const Exercise* b) { return a->name < b->name; });
    QVariantList out;
    for (const Exercise* e : all)
        out << QVariantMap{{"id", toQt(e->id)}, {"name", toQt(e->name)}, {"skill", toString(e->skill)},
                           {"kind", toQt(e->kind)}, {"pattern", toQt(e->pattern)}};
    return out;
}

QStringList App::joints() const {
    QStringList out;
    for (int j = 0; j < kJointCount; ++j) out << toString(static_cast<Joint>(j));
    return out;
}

QStringList App::skills() const {
    QStringList out;
    for (int s = 0; s < kSkillCount; ++s) out << toString(static_cast<Skill>(s));
    return out;
}

QString App::picture(const QString& file) const {
    const QString path = assetRoot() + "/exercises/" + file;
    if (path.startsWith("http")) return webPictures().contains(file) ? path : QString();
    return QFile::exists(path) ? path : QString();
}

QUrl App::howUrl(const QString& id) const {
    if (Prefs::instance()->picChar() == "woman") {
        const QString w = picture("ironlog-" + id + "-how-woman.jpg");
        if (!w.isEmpty()) return urlOf(w);
    }
    return urlOf(picture("ironlog-" + id + "-how.jpg"));
}
QUrl App::extraUrl(const QString& id, const QString& view) const {
    if (Prefs::instance()->picChar() == "woman") {
        const QString w = picture("ironlog-" + id + "-" + view + "-woman.jpg");
        if (!w.isEmpty()) return urlOf(w);
    }
    return urlOf(picture("ironlog-" + id + "-" + view + ".jpg"));
}
QUrl App::muscleUrl(const QString& id) const { return urlOf(picture("ironlog-" + id + "-muscles.jpg")); }
QUrl App::clipUrl(const QString& id) const {
    if (Prefs::instance()->picChar() == "woman") {
        const QString w = picture("clips/ironlog-" + id + "-clip-woman.mp4");
        if (!w.isEmpty()) return urlOf(w);
    }
    return urlOf(picture("clips/ironlog-" + id + "-clip.mp4"));
}
QUrl App::stretchUrl(const QString& key) const { return key.isEmpty() ? QUrl() : howUrl(key); }

QUrl App::assetUrl(const QString& rel) const {
    if (QFile::exists(":/assets/" + rel)) return QUrl("qrc:/assets/" + rel);
    const QString path = assetRoot() + "/" + rel;
    return QFile::exists(path) ? urlOf(path) : QUrl();
}

QString App::readText(const QString& path) const {
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString();
}

QString App::kv(const QString& key, const QString& fallback) const {
    const auto& kv = m_c->log().profile.kv;
    const auto it = kv.find(key.toStdString());
    return it == kv.end() ? fallback : toQt(it->second);
}

void App::setKv(const QString& key, const QString& value) {
    if (kv(key, QStringLiteral("\x01")) == value) return;
    m_c->changeQuietly([&](Log& log) {
        log.profile.kv[key.toStdString()] = value.toStdString();
        log.profile.updatedAt = m_c->nowMs();
    });
}

void App::beep() {
    if (!Prefs::instance()->sounds()) return;
#ifdef Q_OS_WIN
    MessageBeep(MB_OK);   // phones: a bundled sound through Qt Multimedia (backlog I4)
#endif
}
void App::haptic(int) {}
void App::keepScreenOn(bool) {}
qint64 App::nowMs() const { return m_c->nowMs(); }

void App::loadDemo() { m_c->replaceLog(QStringLiteral("Load sample data"), makeSampleLog(m_c->today())); }

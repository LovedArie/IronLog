#include "vm/CoachVM.h"

#include <algorithm>

#include "core/Body.h"
#include "services/CoachData.h"
#include "services/Programs.h"
#include "services/QtConvert.h"

using namespace ironlog;

namespace {

const char* const kDayNames[7] = {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};

QString doseOf(const prehab::Item& item) {
    return item.seconds > 0 ? QStringLiteral("%1 × %2 s").arg(item.sets).arg(item.seconds)
                            : QStringLiteral("%1 × %2").arg(item.sets).arg(item.reps);
}

// "badminton" → "Badminton" for a sport that has no data file.
QString titled(const std::string& id) {
    QString s = toQt(id);
    if (!s.isEmpty()) s[0] = s[0].toUpper();
    return s;
}

} // namespace

CoachVM::CoachVM(QObject* parent) : QObject(parent), m_c(Controller::instance()) { Q_ASSERT(m_c); }

CoachVM* CoachVM::create(QQmlEngine*, QJSEngine*) { return new CoachVM; }

// --------------------------------------------------------------- prehab ----

prehab::Block CoachVM::block() const {
    const Log& log = m_c->log();
    return prehab::buildBlock(body::currentState(log, m_c->today()), log.profile.sport, m_c->catalog(),
                              CoachData::instance().prehab());
}

// The program says how many blocks a week; the data file is the fallback.
int CoachVM::target() const {
    const int fromProgram = Programs::instance().of(m_c->log()).prehabPerWeek;
    return fromProgram > 0 ? fromProgram : CoachData::instance().prehab().weeklyTarget;
}

QVariantMap CoachVM::prehab() const {
    const prehab::Block b = block();
    if (!b.valid) return {{"valid", false}, {"show", false}, {"items", QVariantList()}};
    const int done = prehab::doneThisWeek(m_c->log(), m_c->today());
    const int goal = target();
    QVariantList items;
    for (const prehab::Item& item : b.items) {
        const Exercise* e = m_c->catalog().exercise(item.exerciseId);
        items << QVariantMap{{"exerciseId", toQt(item.exerciseId)},
                             {"name", e ? toQt(e->name) : toQt(item.exerciseId)},
                             {"kind", item.seconds > 0 ? "hold" : "reps"},
                             {"sets", item.sets}, {"reps", item.reps}, {"seconds", item.seconds},
                             {"dose", doseOf(item)},
                             {"why", !item.why.empty() ? toQt(item.why) : e ? toQt(e->why) : QString()}};
    }
    const QString title = toQt(b.title);
    return {
        {"valid", true},
        {"show", done < goal},
        {"id", toQt(b.id)},
        {"title", title},
        {"reason", toQt(b.reason)},
        {"stage", b.stage},
        {"minutes", b.minutes},
        {"done", done},
        {"target", goal},
        {"header", QStringLiteral("%1 · ~%2 min · block %3 of %4 this week")
                       .arg(title).arg(b.minutes).arg(std::min(done + 1, goal)).arg(goal)},
        {"meta", QStringLiteral("~%1 min · %2 of %3 this week").arg(b.minutes).arg(done).arg(goal)},
        {"items", items},
    };
}

QVariantMap CoachVM::prehabPlan() const {
    const QVariantMap p = prehab();
    if (!p.value("valid").toBool()) return {};
    QVariantList items;
    for (const QVariant& v : p.value("items").toList()) {
        QVariantMap item = v.toMap();
        item["repsLow"] = item.value("reps");
        item["repsHigh"] = item.value("reps");
        item["weight"] = 0;
        item["unit"] = toQt(toString(m_c->log().profile.units));
        items << item;
    }
    return {
        {"kind", "prehab"},
        {"title", QStringLiteral("Prehab · ") + p.value("title").toString()},
        {"header", p.value("header")},
        {"minutes", p.value("minutes")},
        {"situation", "normal"},
        {"countsForQuest", false},
        {"items", items},
    };
}

QString CoachVM::logPrehabDone() {
    const prehab::Block b = block();
    if (!b.valid) return {};
    Session s;
    s.date = m_c->today();
    s.minute = m_c->minuteNow();
    s.title = "Prehab · " + b.title;
    s.kind = "prehab";
    s.minutes = b.minutes;
    s.situation = "normal";
    m_c->change(QStringLiteral("Prehab block"), [&](Log& log) { log.sessions.push_back(m_c->stamped(s)); });
    return QStringLiteral("%1 logged · %2 of %3 this week")
        .arg(toQt(b.title)).arg(prehab::doneThisWeek(m_c->log(), m_c->today())).arg(target());
}

// ---------------------------------------------------------------- sport ----

QVariantList CoachVM::sports() const {
    QVariantList out;
    for (const SportProfile& p : CoachData::instance().sports())
        out << QVariantMap{{"id", toQt(p.id)}, {"name", toQt(p.name)}};
    // A sport from an older file that has no data yet stays pickable.
    const std::string& mine = m_c->log().profile.sport;
    if (!mine.empty() && !CoachData::instance().sport(mine))
        out << QVariantMap{{"id", toQt(mine)}, {"name", titled(mine)}};
    out << QVariantMap{{"id", QString()}, {"name", "None"}};
    return out;
}

QString CoachVM::sportId() const { return toQt(m_c->log().profile.sport); }

void CoachVM::setSport(const QString& id) {
    const std::string wanted = id.toStdString();
    if (m_c->log().profile.sport == wanted) return;
    m_c->changeQuietly([&](Log& log) {
        log.profile.sport = wanted;
        if (wanted.empty()) log.profile.sportDays.clear();
        log.profile.updatedAt = m_c->nowMs();
    });
}

QVariantList CoachVM::sportDays() const {
    const std::vector<int>& days = m_c->log().profile.sportDays;
    QVariantList out;
    for (int i = 0; i < 7; ++i)
        out << QVariantMap{{"index", i}, {"label", kDayNames[i]},
                           {"on", std::find(days.begin(), days.end(), i) != days.end()}};
    return out;
}

void CoachVM::toggleSportDay(int index) {
    if (index < 0 || index > 6) return;
    m_c->changeQuietly([&](Log& log) {
        std::vector<int>& days = log.profile.sportDays;
        const auto it = std::find(days.begin(), days.end(), index);
        if (it == days.end()) days.push_back(index);
        else days.erase(it);
        std::sort(days.begin(), days.end());
        log.profile.updatedAt = m_c->nowMs();
    });
}

QVariantMap CoachVM::sportProfile() const {
    const Profile& me = m_c->log().profile;
    if (me.sport.empty()) return {};
    const SportProfile* p = CoachData::instance().sport(me.sport);
    const bool written = p && p->written;
    const QString name = p ? toQt(p->name) : titled(me.sport);

    QStringList dayNames;
    for (int d : me.sportDays)
        if (d >= 0 && d < 7) dayNames << kDayNames[d];

    // The moving warm-up (P8): the sport's own, else the general RAMP.
    static const std::vector<std::string> general = {"ramp1", "ramp2", "ramp3", "ramp4"};
    const std::vector<std::string>& ramp = written && !p->warmup.empty() ? p->warmup : general;
    QVariantList warmup;
    for (std::size_t i = 0; i < ramp.size(); ++i) {
        const Exercise* e = m_c->catalog().exercise(ramp[i]);
        if (!e) continue;
        warmup << QVariantMap{{"letter", i < 4 ? QString(QLatin1Char("RAMP"[i])) : QString()},
                              {"exerciseId", toQt(e->id)}, {"name", toQt(e->name)},
                              {"minutes", (e->seconds + 30) / 60}};
    }
    QVariantList weak;
    if (written)
        for (const auto& w : p->weakSpots) weak << QVariantMap{{"spot", toQt(w.first)}, {"covers", toQt(w.second)}};

    return {
        {"id", toQt(me.sport)},
        {"name", name},
        {"written", written},
        {"days", dayNames.join(QStringLiteral(" · "))},
        {"warmup", warmup},
        {"weakSpots", weak},
        {"unwrittenText", QStringLiteral("The %1 profile isn't written yet. You get the general warm-up; no weak spots listed.")
                              .arg(name.toLower())},
    };
}

bool CoachVM::isSportDay(const QString& iso) const {
    const Profile& me = m_c->log().profile;
    if (me.sport.empty()) return false;
    const int weekday = dateOf(iso, m_c->today()).weekday();
    return std::find(me.sportDays.begin(), me.sportDays.end(), weekday) != me.sportDays.end();
}

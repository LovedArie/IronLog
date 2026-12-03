#include "vm/ProgressVM.h"

#include <algorithm>
#include <cmath>
#include <map>

#include "core/Stats.h"
#include "services/Programs.h"
#include "vm/LogText.h"

using namespace ironlog;

namespace {

const QString kMinus = QStringLiteral("−");

QString shortDate(Date d) { return QLocale::c().toString(toQDate(d), QStringLiteral("d MMM")); }

// "+2.5 lb" · "−3 cm" · "no change"
QString signedText(double delta, const QString& unit, int decimals = 1) {
    if (std::abs(delta) < 0.05) return QStringLiteral("no change");
    return (delta > 0 ? QStringLiteral("+") : kMinus) + text::num(std::abs(delta), decimals) + " " + unit;
}

// Live check-ins, oldest first.
std::vector<BodyCheckIn> checkIns(const Log& log) {
    std::vector<BodyCheckIn> out;
    for (const BodyCheckIn& c : log.checkIns)
        if (!c.deleted) out.push_back(c);
    std::stable_sort(out.begin(), out.end(), [](const BodyCheckIn& a, const BodyCheckIn& b) { return a.date < b.date; });
    return out;
}

bool isTimed(const Log& log, const Catalog& catalog, const std::string& id) {
    if (const Exercise* e = catalog.exercise(id)) return e->kind == "hold";
    for (const StrengthSet& s : stats::setsOf(log, id)) return s.timed();
    return false;
}

QString testTitle(const std::string& id, const QString& sport) {
    if (id == "gassed") return (sport.isEmpty() ? QStringLiteral("Sport") : sport) + QStringLiteral(": time before gassed");
    if (id == "balance-right") return QStringLiteral("Single-leg balance, right");
    if (id == "balance-left") return QStringLiteral("Single-leg balance, left");
    if (id == "reach-right") return QStringLiteral("Reach, right hand on top");
    if (id == "reach-left") return QStringLiteral("Reach, left hand on top");
    return text::capitalized(toQt(id).replace('-', ' '));
}

constexpr int kGoalTestEveryDays = 28;

} // namespace

ProgressVM::ProgressVM(QObject* parent) : QObject(parent), m_c(Controller::instance()) { Q_ASSERT(m_c); }
ProgressVM* ProgressVM::create(QQmlEngine*, QJSEngine*) { return new ProgressVM; }

// ---- strength -----------------------------------------------------------------

QVariantList ProgressVM::recentPrs(int max) const {
    const Log& log = m_c->log();
    const Unit user = log.profile.units;
    std::vector<const StrengthSet*> sets;
    for (const Id& id : stats::personalRecords(log))
        if (const StrengthSet* s = findById(log.sets, id)) sets.push_back(s);
    std::stable_sort(sets.begin(), sets.end(), [](const StrengthSet* a, const StrengthSet* b) { return earlier(*b, *a); });
    QVariantList out;
    for (const StrengthSet* s : sets) {
        if (out.size() >= max) break;
        QString what;
        if (s->timed()) what = QStringLiteral("%1 s hold").arg(s->seconds);
        else if (s->weight <= 0) what = QStringLiteral("body × %1").arg(s->reps);
        else {
            const double e1rm = fromKg(stats::epleyOneRepMax(s->weightKg(), s->reps), user);
            what = QStringLiteral("e1RM %1 %2").arg(text::num(e1rm), toString(user));
        }
        out << QVariantMap{{"setId", toQt(s->id)}, {"exerciseId", toQt(s->exerciseId)},
                           {"name", toQt(m_c->catalog().exerciseName(s->exerciseId))}, {"text", what},
                           {"date", dayMonthLabel(s->date)}, {"iso", isoOf(s->date)}};
    }
    return out;
}

QVariantList ProgressVM::trainedExercises() const {
    const Log& log = m_c->log();
    std::map<std::string, int> count;
    for (const StrengthSet& s : log.sets)
        if (!s.deleted && s.type != "warmup") ++count[s.exerciseId];
    std::vector<std::pair<std::string, int>> order(count.begin(), count.end());
    std::stable_sort(order.begin(), order.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
    QVariantList out;
    for (const auto& [id, n] : order)
        out << QVariantMap{{"id", toQt(id)}, {"name", toQt(m_c->catalog().exerciseName(id))},
                           {"timed", isTimed(log, m_c->catalog(), id)}, {"sets", n}};
    return out;
}

QVariantMap ProgressVM::series(const QString& exerciseId) const {
    const Log& log = m_c->log();
    const Unit user = log.profile.units;
    const std::string id = exerciseId.toStdString();
    const bool timed = isTimed(log, m_c->catalog(), id);
    const auto points = timed ? stats::holdHistory(log, id) : stats::e1rmHistory(log, id);
    // Bodyweight moves have no weight: their "e1RM" is ranked by reps, so say so.
    bool bodyweight = !timed && !points.empty();
    for (const StrengthSet& s : stats::setsOf(log, id))
        if (s.weight > 0) bodyweight = false;

    QVariantList values;
    for (const stats::ProgressPoint& p : points)
        values << (timed || bodyweight ? p.value : std::round(fromKg(p.value, user) * 10.0) / 10.0);
    const QString unit = timed ? QStringLiteral("s") : bodyweight ? QStringLiteral("reps") : toString(user);
    QVariantMap out{{"timed", timed}, {"unit", unit}, {"values", values}, {"count", values.size()},
                    {"labels", QStringList()}, {"changeText", QString()},
                    {"title", timed ? QStringLiteral("Longest hold (s)")
                                    : bodyweight ? QStringLiteral("Best set (reps)")
                                                 : QStringLiteral("Estimated 1RM (%1)").arg(toString(user))}};
    if (!points.empty()) {
        out["labels"] = QStringList{shortDate(points.front().date), shortDate(points.back().date)};
        if (points.size() > 1)
            out["changeText"] = signedText(values.last().toDouble() - values.first().toDouble(), unit) +
                                QStringLiteral(" since %1").arg(shortDate(points.front().date));
    }
    return out;
}

QVariantList ProgressVM::muscleRows(bool all) const {
    const Log& log = m_c->log();
    const Program& program = Programs::instance().of(log);
    const auto sets = stats::weeklyMuscleSets(log, m_c->catalog(), m_c->today());
    QVariantList out;
    for (const std::string& key : allMuscleKeys()) {
        const auto it = sets.find(key);
        const double n = it == sets.end() ? 0.0 : it->second;
        const bool targeted = program.muscleTargets.count(key) > 0;
        if (!all && n <= 0.0 && !targeted) continue;
        const stats::VolumeTarget target = program.targetFor(key);
        const stats::VolumeStatus status = stats::classify(n, target);
        out << QVariantMap{
            {"key", toQt(key)}, {"name", toQt(muscleName(key))}, {"sets", n}, {"text", text::num(n)},
            {"low", target.low}, {"high", target.high},
            {"target", QStringLiteral("%1–%2").arg(target.low).arg(target.high)},
            {"status", status == stats::VolumeStatus::Below ? "below" : status == stats::VolumeStatus::Above ? "above" : "ok"},
            {"fill", target.high > 0 ? std::min(1.0, n / target.high) : 0.0}};
    }
    return out;
}

QString ProgressVM::programName() const { return toQt(Programs::instance().of(m_c->log()).name); }

QVariantMap ProgressVM::stall() const {
    // Stalled = the best of the last 3 training days of an exercise is not above the best before them (F26).
    const Log& log = m_c->log();
    constexpr std::size_t kDays = 3;
    for (const QVariant& v : trainedExercises()) {
        const std::string id = v.toMap().value("id").toString().toStdString();
        const bool timed = v.toMap().value("timed").toBool();
        const auto points = timed ? stats::holdHistory(log, id) : stats::e1rmHistory(log, id);
        if (points.size() < kDays + 2) continue;
        if (m_c->today().toDayNumber() - points.back().date.toDayNumber() > 14) continue;   // not trained lately
        double before = 0.0, recent = 0.0;
        for (std::size_t i = 0; i < points.size(); ++i) {
            double& best = i + kDays >= points.size() ? recent : before;
            best = std::max(best, points[i].value);
        }
        if (recent > before) continue;
        const QString name = toQt(m_c->catalog().exerciseName(id));
        return {{"exerciseId", toQt(id)}, {"name", name}, {"sessions", static_cast<int>(kDays)},
                {"text", QStringLiteral("%1 hasn't gone up for %2 sessions. A lighter week often gets it moving again.")
                             .arg(name).arg(kDays)}};
    }
    return {{"exerciseId", QString()}};
}

// ---- body ---------------------------------------------------------------------

QVariantMap ProgressVM::checkInStatus() const {
    const Log& log = m_c->log();
    const Unit user = bodyUnit(log.profile);
    const Date today = m_c->today();
    const auto all = checkIns(log);
    QVariantMap out{{"due", true}, {"text", QStringLiteral("Not done yet")}, {"last", QString()}};
    if (all.empty()) return out;
    const BodyCheckIn& last = all.back();
    out["last"] = text::weight(last.bodyweight, last.unit, user) +
                  (last.waistCm > 0 ? QStringLiteral(" · %1 cm").arg(text::num(last.waistCm)) : QString());
    const bool thisWeek = last.date >= today.mondayOfWeek();
    out["due"] = !thisWeek;
    if (thisWeek) out["text"] = QStringLiteral("Done %1").arg(dayLabel(last.date));
    else if (today.weekday() == 6) out["text"] = QStringLiteral("Due today");
    else if (today.toDayNumber() - last.date.toDayNumber() > 13) out["text"] = QStringLiteral("Last one: %1").arg(dayMonthLabel(last.date));
    else out["text"] = QStringLiteral("Due Sunday");
    return out;
}

QVariantMap ProgressVM::bodySeries(const QString& what, int weeks) const {
    const Log& log = m_c->log();
    const Unit user = bodyUnit(log.profile);
    const bool waist = what == "waist";
    const QString unit = waist ? QStringLiteral("cm") : toString(user);
    const Date today = m_c->today();
    const Date from = today.addDays(-7 * weeks);

    struct Point { Date date; double value; };
    std::vector<Point> points;
    for (const BodyCheckIn& c : checkIns(log)) {
        if (c.date < from || today < c.date) continue;
        if (waist && c.waistCm <= 0) continue;
        if (!waist && c.bodyweight <= 0) continue;
        points.push_back({c.date, waist ? c.waistCm : std::round(fromKg(toKg(c.bodyweight, c.unit), user) * 10.0) / 10.0});
    }
    if (!waist)   // same unit as entered → show exactly what was typed
        for (Point& p : points)
            for (const BodyCheckIn& c : log.checkIns)
                if (!c.deleted && c.date == p.date && c.unit == user) p.value = c.bodyweight;

    QVariantList values;
    for (const Point& p : points) values << p.value;
    QVariantMap out{{"values", values}, {"count", values.size()}, {"unit", unit}, {"labels", QStringList()},
                    {"changeText", QString()}, {"trendText", QString()}};
    if (points.empty()) return out;
    out["labels"] = QStringList{shortDate(points.front().date), shortDate(points.back().date)};
    if (points.size() < 2) return out;
    out["changeText"] = signedText(points.back().value - points.front().value, unit);
    // The 4-week trend: the latest value against the one closest to 4 weeks before it.
    const long target = points.back().date.toDayNumber() - 28;
    const Point* base = nullptr;
    for (const Point& p : points)
        if (&p != &points.back() && (!base || std::labs(p.date.toDayNumber() - target) < std::labs(base->date.toDayNumber() - target)))
            base = &p;
    if (base) {
        const long days = points.back().date.toDayNumber() - base->date.toDayNumber();
        const long w = std::max(1L, (days + 3) / 7);
        out["trendText"] = signedText(points.back().value - base->value, unit) +
                           QStringLiteral(" in %1 %2").arg(w).arg(w == 1 ? "week" : "weeks");
    }
    return out;
}

QVariantMap ProgressVM::reachSeries(int weeks) const {
    const Log& log = m_c->log();
    const Date today = m_c->today();
    const Date from = today.addDays(-7 * weeks);
    std::vector<const MobilityEntry*> tests;
    for (const MobilityEntry& m : log.mobility)
        if (!m.deleted && !(m.date < from) && !(today < m.date) && (m.reachLeft >= 0 || m.reachRight >= 0)) tests.push_back(&m);
    std::stable_sort(tests.begin(), tests.end(), [](const MobilityEntry* a, const MobilityEntry* b) { return earlier(*a, *b); });

    QVariantList values, sides;
    QStringList labels;
    Date first, last;
    for (const MobilityEntry* m : tests) {
        if (m->reachLeft < 0) continue;
        if (values.isEmpty()) first = m->date;
        last = m->date;
        values << m->reachLeft;
    }
    if (!values.isEmpty()) labels = QStringList{shortDate(first), shortDate(last)};
    auto side = [&](const char* name, int MobilityEntry::*field) {
        int firstValue = -1, lastValue = -1;
        for (const MobilityEntry* m : tests) {
            if (m->*field < 0) continue;
            if (firstValue < 0) firstValue = m->*field;
            lastValue = m->*field;
        }
        if (lastValue < 0) return;
        sides << QVariantMap{{"name", name}, {"text", QStringLiteral("%1 cm").arg(lastValue)},
                             {"change", signedText(lastValue - firstValue, QStringLiteral("cm"))}};
    };
    side("Left hand on top", &MobilityEntry::reachLeft);
    side("Right hand on top", &MobilityEntry::reachRight);
    return {{"values", values}, {"labels", labels}, {"count", values.size()}, {"sides", sides}};
}

QVariantMap ProgressVM::goalTests() const {
    const Log& log = m_c->log();
    const QString sport = text::capitalized(toQt(log.profile.sport));
    // The latest result per test.
    std::map<std::string, const GoalTest*> latest;
    std::vector<std::string> order;
    for (const GoalTest& g : log.goalTests) {
        if (g.deleted) continue;
        auto it = latest.find(g.testId);
        if (it == latest.end()) { latest[g.testId] = &g; order.push_back(g.testId); }
        else if (it->second->date < g.date) it->second = &g;
    }
    QVariantList rows;
    Date newest;
    bool any = false;
    for (const std::string& id : order) {
        const GoalTest* g = latest[id];
        if (!any || newest < g->date) newest = g->date;
        any = true;
        rows << QVariantMap{{"title", testTitle(id, sport)}, {"text", text::num(g->value) + " " + toQt(g->unit)},
                            {"date", shortDate(g->date)}};
    }
    QString due = QStringLiteral("not done yet");
    if (any) {
        const long left = kGoalTestEveryDays - (m_c->today().toDayNumber() - newest.toDayNumber());
        due = left <= 0 ? QStringLiteral("due now") : QStringLiteral("next in %1 %2").arg(left).arg(left == 1 ? "day" : "days");
    }
    return {{"dueText", due}, {"rows", rows}};
}

// ---- check-in sheet -----------------------------------------------------------

QVariantMap ProgressVM::checkInDefaults(const QString& iso) const {
    const Log& log = m_c->log();
    const Unit user = bodyUnit(log.profile);
    const Date day = dateOf(iso, m_c->today());
    QVariantMap out{{"weight", user == Unit::Kg ? 70.0 : 150.0}, {"waist", 80.0}, {"unit", toString(user)},
                    {"weightStep", 0.5}, {"existing", false}, {"hint", QStringLiteral("First check-in: set your numbers.")}};
    const BodyCheckIn* same = nullptr;
    const BodyCheckIn* before = nullptr;
    const auto all = checkIns(log);
    for (const BodyCheckIn& c : all) {
        if (c.date == day) same = &c;
        else if (c.date < day) before = &c;
    }
    const BodyCheckIn* base = same ? same : before ? before : all.empty() ? nullptr : &all.back();
    if (!base) return out;
    out["weight"] = base->unit == user ? base->bodyweight : text::inUnit(base->bodyweight, base->unit, user);
    if (base->waistCm > 0) out["waist"] = base->waistCm;
    out["existing"] = same != nullptr;
    out["hint"] = same ? QStringLiteral("Already logged for %1: saving changes it.").arg(dayLabel(day))
                       : QStringLiteral("Starts at your last check-in (%1).").arg(dayMonthLabel(base->date));
    return out;
}

bool ProgressVM::saveCheckIn(const QString& iso, double weight, double waistCm) {
    if (weight <= 0 || weight > 1500 || waistCm < 0 || waistCm > 400) return false;
    const Date day = dateOf(iso, m_c->today());
    const Unit user = bodyUnit(m_c->log().profile);
    m_c->change(QStringLiteral("Body check-in"), [&](Log& log) {
        for (BodyCheckIn& c : log.checkIns) {
            if (c.deleted || !(c.date == day)) continue;
            c.bodyweight = weight; c.unit = user; c.waistCm = waistCm;
            c = m_c->stamped(c);
            return;
        }
        BodyCheckIn c;
        c.date = day; c.bodyweight = weight; c.unit = user; c.waistCm = waistCm;
        log.checkIns.push_back(m_c->stamped(c));
    });
    return true;
}

#include "vm/PlanVM.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <algorithm>

#include "core/Body.h"
#include "core/Stats.h"
#include "core/Rules.h"
#include "services/Programs.h"
#include "services/RuleBook.h"
#include "services/QtConvert.h"

using namespace ironlog;

namespace {

const char* kLastKey = "plan.last";   // Profile kv: last time's wizard answers, as JSON

QString upperFirst(QString s) {
    if (!s.isEmpty()) s[0] = s[0].toUpper();
    return s;
}

QString num(double v) { return QString::number(v, 'g', 5); }

QString situationLabel(const QString& s) {
    if (s == "cramming") return QStringLiteral("Cramming");
    if (s == "sore") return QStringLiteral("Sore / tired");
    if (s == "sport") return QStringLiteral("Before my sport");
    if (s == "one") return QStringLiteral("One exercise");
    return QStringLiteral("Normal");
}

// data/sports/<id>.json (slice C1): { "name": "Badminton", "warmup": ["ramp1", …] }
QJsonObject sportFile(const Controller* c) {
    const QString id = toQt(c->log().profile.sport);
    if (id.isEmpty()) return {};
    QFile f(c->dataDir() + "/sports/" + id + ".json");
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QJsonDocument::fromJson(f.readAll()).object();
}

// "20 lb × 10, 10, 9" / "30 s, 30 s" — what was done last time.
QString lastText(const Log& log, const std::string& exerciseId, Date today) {
    const std::vector<StrengthSet> sets = stats::lastSets(log, exerciseId, today.addDays(1));
    if (sets.empty()) return {};
    QStringList parts;
    for (const StrengthSet& s : sets) parts << (s.timed() ? QStringLiteral("%1 s").arg(s.seconds) : QString::number(s.reps));
    const StrengthSet& first = sets.front();
    if (first.timed() || first.weight <= 0) return parts.join(", ");
    return QStringLiteral("%1 %2 × %3").arg(num(first.weight), toString(first.unit), parts.join(", "));
}

} // namespace

PlanVM::PlanVM(QObject* parent) : QObject(parent), m_c(Controller::instance()) {
    Q_ASSERT(m_c);
    m_answers = last();
}

PlanVM* PlanVM::create(QQmlEngine*, QJSEngine*) { return new PlanVM; }

// ---- answers -----------------------------------------------------------------

void PlanVM::setMinutes(int v) { if (v != m_answers.minutes) { m_answers.minutes = v; emit answersChanged(); } }
void PlanVM::setSituation(const QString& v) { if (v != m_answers.situation) { m_answers.situation = v; emit answersChanged(); } }
void PlanVM::setPlace(const QString& v) { if (v != m_answers.place) { m_answers.place = v; emit answersChanged(); } }
void PlanVM::setNearby(const QStringList& v) { if (v != m_answers.nearby) { m_answers.nearby = v; emit answersChanged(); } }
void PlanVM::setSore(const QStringList& v) { if (v != m_answers.sore) { m_answers.sore = v; emit answersChanged(); } }

void PlanVM::begin() {
    m_answers = last();
    emit answersChanged();
}

namespace {
// One chip tapped; `alone` ("None", "All over") and the others exclude each other.
QStringList toggled(QStringList list, const QString& item, const QString& alone) {
    if (list.contains(item)) list.removeAll(item);
    else if (item == alone) list = QStringList{item};
    else { list.removeAll(alone); list << item; }
    return list;
}
} // namespace

void PlanVM::toggleNearby(const QString& item) { setNearby(toggled(m_answers.nearby, item, QStringLiteral("None"))); }
void PlanVM::toggleSore(const QString& part) { setSore(toggled(m_answers.sore, part, QStringLiteral("All over"))); }

PlanVM::Answers PlanVM::last() const {
    Answers a;
    const Log& log = m_c->log();
    const auto it = log.profile.kv.find(kLastKey);
    if (it != log.profile.kv.end()) {
        const QJsonObject o = QJsonDocument::fromJson(QByteArray::fromStdString(it->second)).object();
        if (!o.isEmpty()) {
            a.minutes = o.value("minutes").toInt(30);
            a.situation = o.value("situation").toString("normal");
            a.place = o.value("place").toString("home");
            a.nearby.clear();
            for (const QJsonValue& v : o.value("nearby").toArray()) a.nearby << v.toString();
            for (const QJsonValue& v : o.value("sore").toArray()) a.sore << v.toString();
            a.known = true;
        }
    }
    if (!a.known) {
        // Nothing remembered (an imported or older log): go by the last session.
        const Session* latest = nullptr;
        for (const Session& s : log.sessions) {
            if (s.deleted || (s.kind != "strength" && s.kind != "recovery")) continue;
            if (!latest || earlier(*latest, s)) latest = &s;
        }
        if (latest) {
            const int options[] = {15, 20, 30, 45, 60, 90};
            int best = 30;
            for (int o : options)
                if (std::abs(o - latest->minutes) < std::abs(best - latest->minutes)) best = o;
            a.minutes = latest->minutes > 0 ? best : 30;
            if (!latest->situation.empty()) a.situation = toQt(latest->situation);
            if (!latest->place.empty()) a.place = toQt(latest->place);
            a.known = true;
        }
    }
    if (a.situation == "sport" && !hasSport()) a.situation = QStringLiteral("normal");
    return a;
}

void PlanVM::remember(const Answers& a) {
    QJsonObject o;
    o["minutes"] = a.minutes;
    o["situation"] = a.situation;
    o["place"] = a.place;
    o["nearby"] = QJsonArray::fromStringList(a.nearby);
    o["sore"] = QJsonArray::fromStringList(a.sore);
    const std::string json = QJsonDocument(o).toJson(QJsonDocument::Compact).toStdString();
    const auto& kv = m_c->log().profile.kv;
    const auto it = kv.find(kLastKey);
    if (it != kv.end() && it->second == json) return;
    m_c->changeQuietly([&](Log& log) {
        log.profile.kv[kLastKey] = json;
        log.profile.updatedAt = m_c->nowMs();
    });
    emit answersChanged();
}

// ---- profile facts -----------------------------------------------------------

bool PlanVM::hasSport() const { return !m_c->log().profile.sport.empty(); }

QString PlanVM::sportName() const {
    if (!hasSport()) return {};
    const QString name = sportFile(m_c).value("name").toString();
    return name.isEmpty() ? upperFirst(toQt(m_c->log().profile.sport)) : name;
}

QString PlanVM::placeSummary(const QString& place) const {
    const auto& equipment = m_c->log().profile.equipment;
    const auto it = equipment.find(place.toStdString());
    if (it == equipment.end()) return QStringLiteral("Not set up yet");
    QStringList parts;
    const std::vector<double>& db = it->second.dumbbells;
    if (!db.empty()) {
        const auto [lo, hi] = std::minmax_element(db.begin(), db.end());
        parts << (db.size() == 1 ? QStringLiteral("DB %1 lb").arg(num(*lo)) : QStringLiteral("DB %1–%2 lb").arg(num(*lo), num(*hi)));
    }
    for (const std::string& item : it->second.other) parts << toQt(item).toLower();
    if (parts.isEmpty()) return QStringLiteral("Bodyweight only");
    if (parts.size() > 5) parts = parts.mid(0, 4) << QStringLiteral("+%1 more").arg(parts.size() - 4);
    return parts.join(", ");
}

bool PlanVM::quietOnly() const { return m_c->log().profile.quietOnly; }
bool PlanVM::smallSpace() const { return m_c->log().profile.smallSpace; }

void PlanVM::setQuietOnly(bool on) {
    if (on == quietOnly()) return;
    m_c->changeQuietly([&](Log& log) { log.profile.quietOnly = on; log.profile.updatedAt = m_c->nowMs(); });
}

void PlanVM::setSmallSpace(bool on) {
    if (on == smallSpace()) return;
    m_c->changeQuietly([&](Log& log) { log.profile.smallSpace = on; log.profile.updatedAt = m_c->nowMs(); });
}

// ---- the plan ----------------------------------------------------------------

planner::Context PlanVM::contextOf(const Answers& a) const {
    planner::Context ctx;
    ctx.minutes = a.minutes;
    ctx.situation = a.situation.toStdString();
    ctx.place = a.place.toStdString();
    ctx.nearby = toStd(a.nearby);
    ctx.sore = toStd(a.sore);
    {
        const Log& log = m_c->log();
        const rules::RuleSet& book = RuleBook::instance();
        const rules::Result r = rules::evaluate(log, log.profile, m_c->catalog(), book, m_c->today());
        for (const rules::Gate& g : book.gates)
            if (g.kind == "exercise" && !r.passed(g.id)) ctx.locked.push_back(g.target);
    }
    if (a.situation == "sport") {
        ctx.sportName = sportName().toStdString();
        const Catalog& catalog = m_c->catalog();
        for (const QJsonValue& v : sportFile(m_c).value("warmup").toArray()) {
            // Entries are exercise ids; anything else is ignored (→ the default RAMP).
            const std::string id = (v.isObject() ? v.toObject().value("id") : v).toString().toStdString();
            if (catalog.exercise(id)) ctx.sportWarmup.push_back(id);
        }
    }
    return ctx;
}

QVariantMap PlanVM::buildFrom(const Answers& a) {
    const Log& log = m_c->log();
    const Date today = m_c->today();
    m_ctx = contextOf(a);
    const planner::SessionPlan plan = planner::buildSession(log.profile, m_ctx, log, m_c->catalog(), Programs::instance().of(log),
                                                            body::currentState(log, today), today);
    m_canUndoSwap = false;
    setPlan(plan);
    remember(a);
    return current();
}

QVariantMap PlanVM::build() { return buildFrom(m_answers); }

QVariant PlanVM::sameAsLast() {
    const Answers a = last();
    if (!a.known) return QVariant::fromValue(nullptr);
    m_answers = a;
    emit answersChanged();
    return buildFrom(a);
}

QString PlanVM::lastSummary() const {
    const Answers a = last();
    if (!a.known) return {};
    if (a.situation == "one") return situationLabel(a.situation);   // its length is fixed, not an answer
    QStringList parts{QStringLiteral("%1 min").arg(a.minutes), situationLabel(a.situation)};
    if (a.situation == "normal" || a.situation == "sore") parts << upperFirst(a.place);
    return parts.join(" · ");
}

void PlanVM::setPlan(const planner::SessionPlan& plan) {
    m_plan = plan;
    m_hasPlan = true;
    ++m_planRev;
    emit planChanged();
}

QVariantMap PlanVM::current() const { return m_hasPlan ? toMap(m_plan) : QVariantMap(); }

QVariantMap PlanVM::toMap(const planner::SessionPlan& plan) const {
    const Log& log = m_c->log();
    const Date today = m_c->today();
    const body::State state = body::currentState(log, today);
    QVariantList items;
    for (std::size_t i = 0; i < plan.items.size(); ++i) {
        const planner::PlanItem& it = plan.items[i];
        // RAMP steps have no picture: a letter tile instead (R, A, M, P).
        const QString letter = it.pattern == "warmup" ? QString(QLatin1Char("RAMP"[std::min<std::size_t>(i, 3)])) : QString();
        items << QVariantMap{
            {"exerciseId", toQt(it.exerciseId)}, {"name", toQt(it.name)}, {"kind", toQt(it.kind)},
            {"pattern", toQt(it.pattern)}, {"sets", it.sets}, {"reps", it.reps}, {"seconds", it.seconds},
            {"weight", it.weight}, {"unit", toString(it.unit)}, {"restSeconds", it.restSeconds},
            {"why", toQt(it.why)}, {"cue", toQt(it.cue)}, {"isNew", it.isNew},
            {"lastText", lastText(log, it.exerciseId, today)}, {"whyLines", toQt(it.whyLines)}, {"letter", letter},
            {"canSwap", !planner::swapOptions(plan, i, log.profile, m_ctx, m_c->catalog(), state).empty()},
        };
    }
    return {
        {"title", toQt(plan.title)}, {"kind", toQt(plan.kind)}, {"slot", toQt(plan.slot)},
        {"minutes", plan.minutes}, {"mainMinutes", plan.mainMinutes},
        {"situation", toQt(plan.situation)}, {"place", toQt(plan.place)}, {"nearby", toQt(m_ctx.nearby)},
        {"warmup", QVariantMap{{"text", toQt(plan.warmupText)}, {"minutes", plan.warmupMinutes}}},
        {"stretchMinutes", plan.stretchMinutes}, {"cooldown", toQt(plan.cooldown)},
        {"notes", toQt(plan.notes)}, {"limits", toQt(plan.limits)},
        {"xp", 0},   // the game slice fills this in: GameVM.previewXp(plan)
        {"items", items},
    };
}

// ---- swap (TN-7) -------------------------------------------------------------

QVariantList PlanVM::swapOptions(int index) const {
    QVariantList out;
    if (!m_hasPlan || index < 0) return out;
    const Log& log = m_c->log();
    const Catalog& catalog = m_c->catalog();
    const body::State state = body::currentState(log, m_c->today());
    for (const std::string& id : planner::swapOptions(m_plan, static_cast<std::size_t>(index), log.profile, m_ctx, catalog, state)) {
        const Exercise* e = catalog.exercise(id);
        if (!e) continue;
        out << QVariantMap{{"id", toQt(id)}, {"name", toQt(e->name)}, {"reason", toQt(e->why)}};
    }
    return out;
}

bool PlanVM::swap(int index, const QString& exerciseId) {
    if (!m_hasPlan || index < 0) return false;
    const Log& log = m_c->log();
    const Date today = m_c->today();
    planner::SessionPlan next = m_plan;
    if (!planner::swap(next, static_cast<std::size_t>(index), exerciseId.toStdString(), log.profile, m_ctx, log,
                       m_c->catalog(), body::currentState(log, today), today))
        return false;
    m_beforeSwap = m_plan;
    m_canUndoSwap = true;
    setPlan(next);
    return true;
}

void PlanVM::undoSwap() {
    if (!m_canUndoSwap) return;
    m_canUndoSwap = false;
    setPlan(m_beforeSwap);
}

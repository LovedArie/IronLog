#include "vm/RulesVM.h"

#include <algorithm>
#include <cmath>

#include "services/QtConvert.h"
#include "services/RuleBook.h"

using namespace ironlog;

namespace {

QString number(double v) {
    return std::fabs(v - std::round(v)) < 1e-9 ? QString::number(std::lround(v)) : QString::number(v, 'f', 1);
}

} // namespace

RulesVM::RulesVM(QObject* parent) : QObject(parent), m_c(Controller::instance()) {
    Q_ASSERT(m_c);
}

RulesVM* RulesVM::create(QQmlEngine*, QJSEngine*) { return new RulesVM; }

// Evaluated on every call, on purpose: a cache cleared by logChanged() would
// still be stale for bindings that re-run on the same signal before us.
rules::Result RulesVM::result() const {
    const Log& log = m_c->log();
    return rules::evaluate(log, log.profile, m_c->catalog(), RuleBook::instance(), m_c->today());
}

// ---- offers ------------------------------------------------------------------

QVariantMap RulesVM::currentOffer() const {
    const rules::Result r = result();
    if (r.offers.empty()) return {};
    const rules::Offer& o = r.offers.front();   // at most one on Today (ADR-027)
    return {{"id", toQt(o.id)}, {"tests", o.tests}, {"over", toQt(o.over)}, {"title", toQt(o.title)},
            {"text", toQt(o.text)}, {"accept", toQt(o.accept)}, {"why", toQt(o.why)}, {"source", toQt(o.source)}};
}

QString RulesVM::respond(const QString& offerId, bool accepted) {
    const std::string id = offerId.toStdString();
    const rules::Result r = result();
    const auto it = std::find_if(r.offers.begin(), r.offers.end(), [&](const rules::Offer& o) { return o.id == id; });
    if (it == r.offers.end()) return {};
    const rules::Offer offer = *it;             // a copy: change() re-evaluates
    if (offer.tests && accepted) return {};     // "Start" opens the tests; nothing to store yet

    const Date today = m_c->today();
    const qint64 now = m_c->nowMs();
    TriggerResponse answer;
    answer.date = today;
    answer.triggerId = id;
    answer.accepted = accepted;
    answer = m_c->stamped(answer);

    m_c->change(accepted ? toQt(offer.title) : QStringLiteral("Not now"), [&](Log& log) {
        log.triggers.push_back(answer);
        if (!accepted) return;
        for (const rules::Effect& e : offer.effects)
            log.profile.kv[e.key] = rules::resolveValue(e.value, today);
        log.profile.updatedAt = now;
    });
    if (accepted) return toQt(offer.snack);
    return QStringLiteral("Hidden for %1 days").arg(RuleBook::instance().notNowDays);
}

// ---- gates -------------------------------------------------------------------

QVariantList RulesVM::gates() const {
    const rules::Result r = result();
    QVariantList out;
    for (const rules::Gate& g : RuleBook::instance().gates)
        out << QVariantMap{{"id", toQt(g.id)}, {"title", toQt(g.title)}, {"text", toQt(g.text)},
                           {"kind", toQt(g.kind)}, {"target", toQt(g.target)}, {"passed", r.passed(g.id)}};
    return out;
}

bool RulesVM::gatePassed(const QString& gateId) const { return result().passed(gateId.toStdString()); }

QStringList RulesVM::lockedExercises() const {
    const rules::Result r = result();
    QStringList out;
    for (const rules::Gate& g : RuleBook::instance().gates)
        if (g.kind == "exercise" && !r.passed(g.id)) out << toQt(g.target);
    return out;
}

// ---- goal tests ----------------------------------------------------------------

int RulesVM::testsDueCount() const { return static_cast<int>(result().testsDue.size()); }

const rules::GoalTestDef* RulesVM::testOfRecord(const QString& recordId) const {
    const std::string id = recordId.toStdString();
    for (const rules::GoalTestDef& t : RuleBook::instance().tests) {
        const std::vector<std::string> ids = t.recordIds();
        if (std::find(ids.begin(), ids.end(), id) != ids.end()) return &t;
    }
    return nullptr;
}

// The newest earlier value. The reach test is also measured in the weekly
// stretch (MobilityEntry), so its "last time" may come from there.
RulesVM::Last RulesVM::lastValue(const QString& recordId) const {
    const Log& log = m_c->log();
    Last last;
    if (const auto t = rules::lastTest(log, recordId.toStdString())) {
        last.any = true; last.date = t->date; last.value = t->value;
    }
    if (recordId == "reach-right" || recordId == "reach-left") {
        const bool right = recordId == "reach-right";
        for (const MobilityEntry& m : log.mobility) {
            const int v = right ? m.reachRight : m.reachLeft;
            if (m.deleted || v < 0) continue;
            if (!last.any || last.date < m.date) { last.any = true; last.date = m.date; last.value = v; }
        }
    }
    return last;
}

QString RulesVM::valueText(const QString& testId, double value) const {
    const rules::GoalTestDef* t = RuleBook::instance().test(testId.toStdString());
    if (!t) t = testOfRecord(testId);
    if (!t) return number(value);
    if (t->id == "reach" && value <= 0.0) return QStringLiteral("Touching");
    const bool top = t->input == "choice" && !t->choices.empty() && value >= t->choices.back();
    return number(value) + (top ? QStringLiteral("+ ") : QStringLiteral(" ")) + toQt(t->unit);
}

QString RulesVM::delta(const QString& recordId, double value) const {
    const Last last = lastValue(recordId);
    if (!last.any) return {};
    const rules::GoalTestDef* t = testOfRecord(recordId);
    return toQt(rules::deltaText(value, last.value, t && t->lowerIsBetter));
}

QVariantList RulesVM::testPlan() const {
    const Log& log = m_c->log();
    const Date today = m_c->today();
    const rules::Result r = result();
    const rules::RuleSet& set = RuleBook::instance();
    QString sport = toQt(log.profile.sport);
    if (sport.isEmpty() || sport == "none") sport = QStringLiteral("sport");

    QVariantList out;
    for (const rules::GoalTestDef& t : set.tests) {
        const bool due = std::find(r.testsDue.begin(), r.testsDue.end(), t.id) != r.testsDue.end();
        if (!r.testsDue.empty() && !due) continue;
        // None due ("Do them now"): every test whose own conditions hold.
        if (r.testsDue.empty()) {
            const bool fits = std::all_of(t.when.begin(), t.when.end(), [&](const rules::Condition& c) {
                return rules::holds(c, log, log.profile, m_c->catalog(), today, &r.passedGates);
            });
            if (!fits) continue;
        }
        QVariantList sides;
        const auto addSide = [&](const QString& key, const QString& label, const QString& recordId) {
            const Last last = lastValue(recordId);
            sides << QVariantMap{
                {"key", key}, {"label", label}, {"recordId", recordId}, {"hasLast", last.any}, {"last", last.value},
                {"lastText", last.any ? QStringLiteral("%1 · %2").arg(valueText(toQt(t.id), last.value), dayMonthLabel(last.date).section(' ', 1))
                                      : QStringLiteral("first time")}};
        };
        if (t.sides.empty()) addSide(QString(), QString(), toQt(t.id));
        for (const rules::TestSide& s : t.sides) addSide(toQt(s.key), toQt(s.label), toQt(t.id + "-" + s.key));

        QVariantList choices;
        for (int c : t.choices) choices << c;
        out << QVariantMap{
            {"id", toQt(t.id)}, {"name", toQt(t.name)}, {"skill", toQt(t.skill)}, {"input", toQt(t.input)},
            {"how", toQt(t.how).replace("{sport}", sport)}, {"safety", toQt(t.safety)}, {"unit", toQt(t.unit)},
            {"lowerIsBetter", t.lowerIsBetter}, {"maxSeconds", t.maxSeconds}, {"choices", choices},
            {"later", toQt(t.later)}, {"passAtLeast", t.passAtLeast}, {"passText", toQt(t.passText)},
            {"sides", sides}};
    }
    return out;
}

QString RulesVM::saveTests(const QVariantList& results) {
    const Date today = m_c->today();
    std::vector<GoalTest> records;
    for (const QVariant& v : results) {
        const QVariantMap m = v.toMap();
        const QString recordId = m.value("recordId").toString();
        const rules::GoalTestDef* t = testOfRecord(recordId);
        if (!t) continue;
        GoalTest g;
        g.date = today;
        g.testId = recordId.toStdString();
        g.value = m.value("value").toDouble();
        g.unit = t->unit;
        records.push_back(m_c->stamped(g));
    }
    // Remember that the card was answered: tests that were skipped or left
    // for "after my next game" come back in 7 days, not at once.
    TriggerResponse answer;
    answer.date = today;
    answer.triggerId = rules::kTestsOfferId;
    answer.accepted = true;
    answer = m_c->stamped(answer);

    m_c->change(QStringLiteral("Goal tests"), [&](Log& log) {
        for (const GoalTest& g : records) {
            // One result per test and day: a redo on the same day replaces it.
            for (GoalTest& old : log.goalTests)
                if (!old.deleted && old.date == today && old.testId == g.testId) { old.deleted = true; old.updatedAt = g.updatedAt; }
            log.goalTests.push_back(g);
        }
        log.triggers.push_back(answer);
    });
    if (records.empty()) return QStringLiteral("No test saved · asking again in a week");
    return QStringLiteral("Saved to Progress → Body · next tests in %1 weeks").arg(RuleBook::instance().testEveryDays / 7);
}

QVariantList RulesVM::testHistory(const QString& recordId) const {
    std::vector<const GoalTest*> all;
    for (const GoalTest& g : m_c->log().goalTests)
        if (!g.deleted && g.testId == recordId.toStdString()) all.push_back(&g);
    std::stable_sort(all.begin(), all.end(), [](const GoalTest* a, const GoalTest* b) { return a->date < b->date; });
    QVariantList out;
    for (const GoalTest* g : all)
        out << QVariantMap{{"date", isoOf(g->date)}, {"label", dayMonthLabel(g->date).section(' ', 1)}, {"value", g->value}};
    return out;
}

QString RulesVM::nextTestsText() const {
    if (!result().testsDue.empty()) return QStringLiteral("Goal tests are due");
    const rules::RuleSet& set = RuleBook::instance();
    std::optional<Date> next;
    for (const rules::GoalTestDef& t : set.tests)
        if (const auto d = rules::nextDue(m_c->log(), set, t); d && (!next || *d < *next)) next = d;
    return next ? QStringLiteral("Next tests: %1").arg(dayMonthLabel(*next)) : QString();
}

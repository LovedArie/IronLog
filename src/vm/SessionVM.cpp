#include "vm/SessionVM.h"

#include <algorithm>
#include <cstdlib>

#include "core/Stats.h"
#include "services/QtConvert.h"
#include "vm/App.h"
#include "vm/Prefs.h"

using namespace ironlog;

namespace {

constexpr int kCountdownMs = 3000;       // 3-2-1 before a hold
constexpr int kDefaultRestSec = 90;      // the plan's 60–90 s; Settings can change it

// Settings → Default rest (Profile kv "rest.seconds"), for items without their own.
int settingsRest(const Profile& p) {
    const auto it = p.kv.find("rest.seconds");
    const int v = it == p.kv.end() ? 0 : std::atoi(it->second.c_str());
    return v > 0 ? v : kDefaultRestSec;
}

bool usesDumbbells(const Exercise* e) {
    if (!e) return false;
    for (const auto& group : e->equipment)
        if (std::find(group.begin(), group.end(), "Dumbbells") != group.end()) return true;
    return false;
}

QVariantMap setMap(const StrengthSet& s, bool pr) {
    return {{"id", toQt(s.id)}, {"weight", s.weight}, {"unit", toString(s.unit)}, {"reps", s.reps},
            {"seconds", s.seconds}, {"rir", s.rir}, {"type", toQt(s.type)}, {"note", toQt(s.note)}, {"pr", pr}};
}

} // namespace

SessionVM::SessionVM(QObject* parent) : QObject(parent), m_c(Controller::instance()) {
    Q_ASSERT(m_c);
    m_timer.setInterval(250);
    connect(&m_timer, &QTimer::timeout, this, &SessionVM::tick);
    // Undo / redo / deletes change the done sets: show them.
    connect(m_c, &Controller::logChanged, this, &SessionVM::bump);
}

SessionVM* SessionVM::create(QQmlEngine*, QJSEngine*) { return new SessionVM; }

qint64 SessionVM::now() const { return m_c->nowMs(); }

void SessionVM::bump() {
    ++m_rev;
    emit changed();
}

SessionVM::Item* SessionVM::current() {
    return m_active && m_index >= 0 && m_index < static_cast<int>(m_items.size()) ? &m_items[static_cast<std::size_t>(m_index)] : nullptr;
}
const SessionVM::Item* SessionVM::current() const { return const_cast<SessionVM*>(this)->current(); }

std::vector<StrengthSet> SessionVM::doneSets(const Id& sessionId, const std::string& exerciseId) const {
    std::vector<StrengthSet> out;
    for (const StrengthSet& s : m_c->log().sets)
        if (!s.deleted && s.sessionId == sessionId && s.exerciseId == exerciseId) out.push_back(s);
    std::stable_sort(out.begin(), out.end(), [](const StrengthSet& a, const StrengthSet& b) {
        return a.minute != b.minute ? a.minute < b.minute : a.updatedAt < b.updatedAt;
    });
    return out;
}

QString SessionVM::miniText() const {
    const Item* it = current();
    if (!it) return {};
    const int done = static_cast<int>(doneSets(m_sessionId, it->exerciseId).size());
    const QString what = it->kind == "hold" ? QStringLiteral("hold") : QStringLiteral("set");
    if (done >= it->sets) return QStringLiteral("%1 · all %2s done").arg(toQt(it->name), what);
    return QStringLiteral("%1 · %2 %3 of %4").arg(toQt(it->name), what).arg(done + 1).arg(it->sets);
}

bool SessionVM::start(const QVariantMap& plan) {
    if (m_active) return false;
    std::vector<Item> items;
    for (const QVariant& v : plan.value("items").toList()) {
        const QVariantMap m = v.toMap();
        Item it;
        it.exerciseId = toStd(m.value("exerciseId").toString());
        if (it.exerciseId.empty()) continue;
        const Exercise* e = m_c->catalog().exercise(it.exerciseId);
        it.name = toStd(m.value("name").toString());
        if (it.name.empty()) it.name = m_c->catalog().exerciseName(it.exerciseId);
        it.kind = toStd(m.value("kind", e ? toQt(e->kind) : QStringLiteral("reps")).toString());
        it.sets = std::max(1, m.value("sets", 3).toInt());
        it.reps = m.value("reps").toInt();
        it.seconds = m.value("seconds").toInt();
        if (it.kind == "hold" && it.seconds <= 0) it.seconds = e && e->seconds > 0 ? e->seconds : 30;
        if (it.kind != "hold" && it.reps <= 0) it.reps = e ? e->repsLow : 8;
        it.weight = std::max(0.0, m.value("weight").toDouble());
        unitFromString(toStd(m.value("unit", "lb").toString()), it.unit);
        it.rest = m.value("restSeconds").toInt();
        it.why = toStd(m.value("why").toString());
        it.cue = toStd(m.value("cue").toString());
        it.lastText = toStd(m.value("lastText").toString());
        it.isNew = m.value("isNew").toBool();
        it.curWeight = it.weight; it.curReps = it.reps; it.curSeconds = it.seconds;
        items.push_back(std::move(it));
    }
    if (items.empty()) return false;

    m_items = std::move(items);
    m_index = 0;
    m_title = plan.value("title").toString();
    m_kind = plan.value("kind", "strength").toString();
    m_situation = plan.value("situation", "normal").toString();
    m_place = plan.value("place", "home").toString();
    m_startMs = m_c->nowMs();
    m_restEnds = m_restTotal = 0;
    m_restBeeped = true;
    m_holdPhase = "idle";
    m_curRir = -1; m_curType = "working"; m_curNote.clear();

    Session s;
    s.date = m_c->today(); s.minute = m_c->minuteNow();
    s.title = toStd(m_title); s.kind = toStd(m_kind);
    s.situation = toStd(m_situation); s.place = toStd(m_place);
    s = m_c->stamped(s);
    m_sessionId = s.id;
    m_active = true;                     // before the write: its logChanged → bump() shows the session
    m_c->changeQuietly([&](Log& log) { log.sessions.push_back(s); });
    m_timer.start();
    bump();
    return true;
}

QVariantMap SessionVM::view() const {
    if (!m_active) return {{"active", false}};
    const std::vector<Id> prs = stats::personalRecords(m_c->log());
    int logged = 0, total = 0;
    QVariantList all;                       // every exercise, for the session list
    for (const Item& it : m_items) {
        const int n = static_cast<int>(doneSets(m_sessionId, it.exerciseId).size());
        logged += std::min(it.sets, n);
        total += it.sets;
        all << QVariantMap{{"name", toQt(it.name)}, {"kind", toQt(it.kind)}, {"sets", it.sets}, {"done", n},
                           {"reps", it.reps}, {"seconds", it.seconds}, {"weight", it.weight}, {"unit", toString(it.unit)}};
    }
    const Item& it = *current();
    QVariantList done;
    const auto sets = doneSets(m_sessionId, it.exerciseId);
    for (const StrengthSet& s : sets)
        done << setMap(s, std::find(prs.begin(), prs.end(), s.id) != prs.end());
    const bool isLast = m_index == static_cast<int>(m_items.size()) - 1;
    const QVariantMap item{
        {"exerciseId", toQt(it.exerciseId)}, {"name", toQt(it.name)}, {"kind", toQt(it.kind)}, {"sets", it.sets},
        {"weight", it.weight}, {"unit", toString(it.unit)}, {"reps", it.reps}, {"seconds", it.seconds},
        {"why", toQt(it.why)}, {"cue", toQt(it.cue)}, {"isNew", it.isNew}, {"lastText", toQt(it.lastText)},
        {"curWeight", it.curWeight}, {"curReps", it.curReps}, {"curSeconds", it.curSeconds},
        {"curRir", m_curRir}, {"curType", m_curType}, {"curNote", m_curNote},
        {"next", static_cast<int>(sets.size())}, {"allDone", static_cast<int>(sets.size()) >= it.sets}, {"done", done},
    };
    return {
        {"active", true}, {"title", m_title}, {"kind", m_kind}, {"index", m_index},
        {"count", static_cast<int>(m_items.size())}, {"setsLogged", logged}, {"setsTotal", total},
        {"startMs", m_startMs}, {"isLast", isLast}, {"restEndsMs", m_restEnds}, {"restTotalMs", m_restTotal},
        {"hold", QVariantMap{{"phase", m_holdPhase}, {"endsAt", m_holdEnds}, {"startedAt", m_holdStarted}}},
        {"item", item}, {"items", all},
        {"nextName", isLast ? QString() : toQt(m_items[static_cast<std::size_t>(m_index) + 1].name)},
    };
}

// ---- the open set ---------------------------------------------------------

void SessionVM::stepWeight(int direction) {
    Item* it = current();
    if (!it || direction == 0) return;
    const Exercise* e = m_c->catalog().exercise(it->exerciseId);
    const auto& equipment = m_c->log().profile.equipment;
    const auto kit = equipment.find(toStd(m_place));
    // Dumbbells: jump to the next weight that physically exists here (arc42 §8.7).
    if (it->unit == Unit::Lb && usesDumbbells(e) && kit != equipment.end() && !kit->second.dumbbells.empty()) {
        std::vector<double> have = kit->second.dumbbells;
        std::sort(have.begin(), have.end());
        if (direction > 0) {
            const auto up = std::upper_bound(have.begin(), have.end(), it->curWeight);
            if (up != have.end()) it->curWeight = *up;
        } else {
            const auto low = std::lower_bound(have.begin(), have.end(), it->curWeight);
            it->curWeight = low == have.begin() ? 0.0 : *(low - 1);
        }
    } else {
        const double step = it->unit == Unit::Kg ? 2.5 : 5.0;
        it->curWeight = std::max(0.0, it->curWeight + direction * step);
    }
    bump();
}

void SessionVM::setWeight(double weight) {
    if (Item* it = current()) { it->curWeight = std::clamp(weight, 0.0, 2500.0); bump(); }
}

void SessionVM::setReps(int reps) {
    if (Item* it = current()) { it->curReps = std::clamp(reps, 1, 100); bump(); }
}

void SessionVM::setHoldSeconds(int seconds) {
    Item* it = current();
    if (!it || m_holdPhase != "idle") return;     // not while the ring runs
    it->curSeconds = std::clamp(seconds, 5, 3600);
    bump();
}

void SessionVM::setExtra(int rir, const QString& type, const QString& note) {
    m_curRir = std::clamp(rir, -1, 10);
    m_curType = type.isEmpty() ? QStringLiteral("working") : type;
    m_curNote = note;
    bump();
}

void SessionVM::addSet(int reps, int seconds) {
    Item* it = current();
    if (!it) return;
    StrengthSet s;
    s.date = m_c->today(); s.minute = m_c->minuteNow(); s.sessionId = m_sessionId;
    s.exerciseId = it->exerciseId; s.weight = it->curWeight; s.unit = it->unit;
    s.reps = reps; s.seconds = seconds;
    s.rir = m_curRir; s.type = toStd(m_curType); s.note = toStd(m_curNote);
    s = m_c->stamped(s);
    m_curRir = -1; m_curType = "working"; m_curNote.clear();
    m_c->change(QStringLiteral("Log set"), [&](Log& log) { log.sets.push_back(s); });
    startRest();
    bump();
}

void SessionVM::logSet() {
    const Item* it = current();
    if (!it || it->kind == "hold") return;
    addSet(it->curReps, 0);
}

void SessionVM::startRest() {
    const Item* it = current();
    if (!it) return;
    const bool lastSet = static_cast<int>(doneSets(m_sessionId, it->exerciseId).size()) >= it->sets;
    const bool lastItem = m_index == static_cast<int>(m_items.size()) - 1;
    if (lastSet && lastItem) { m_restEnds = m_restTotal = 0; m_restBeeped = true; return; }
    const int sec = it->rest > 0 ? it->rest : settingsRest(m_c->log().profile);
    m_restTotal = qint64(std::max(5, sec)) * 1000;
    m_restEnds = m_c->nowMs() + m_restTotal;
    m_restBeeped = false;
}

// ---- holds -----------------------------------------------------------------

void SessionVM::holdStart() {
    const Item* it = current();
    if (!it || it->kind != "hold" || m_holdPhase != "idle") return;
    m_holdPhase = "countdown";
    m_holdEnds = m_c->nowMs() + kCountdownMs;
    m_restEnds = m_restTotal = 0;      // the rest is over once you start
    m_restBeeped = true;
    bump();
}

void SessionVM::holdStop() {
    if (m_holdPhase == "countdown") { m_holdPhase = "idle"; bump(); return; }
    if (m_holdPhase != "holding") return;
    const int held = static_cast<int>((m_c->nowMs() - m_holdStarted) / 1000);
    m_holdPhase = "idle";
    if (held >= 1) addSet(0, held);
    else bump();
}

void SessionVM::tick() {
    const qint64 t = m_c->nowMs();
    if (m_holdPhase == "countdown" && t >= m_holdEnds) {
        const Item* it = current();
        m_holdPhase = "holding";
        m_holdStarted = t;
        m_holdEnds = t + qint64(it ? it->curSeconds : 30) * 1000;
        emit holdOver();               // the "go" beep
        bump();
    } else if (m_holdPhase == "holding" && t >= m_holdEnds) {
        const Item* it = current();
        m_holdPhase = "idle";
        emit holdOver();
        addSet(0, it ? it->curSeconds : 30);
    }
    if (!m_restBeeped && m_restEnds > 0 && t >= m_restEnds) {
        m_restBeeped = true;
        emit restOver();
        bump();
    }
    emit ticked();
}

// ---- rest ------------------------------------------------------------------

void SessionVM::restAdjust(int seconds) {
    if (m_restEnds <= 0) return;
    const qint64 t = m_c->nowMs();
    m_restEnds = std::max(t, m_restEnds) + qint64(seconds) * 1000;
    if (m_restEnds < t) m_restEnds = t;
    m_restTotal = std::max<qint64>(m_restTotal + qint64(seconds) * 1000, m_restEnds - t);
    m_restBeeped = m_restEnds <= t;
    bump();
}

void SessionVM::restSkip() {
    m_restEnds = m_restTotal = 0;
    m_restBeeped = true;
    bump();
}

// ---- moving around ---------------------------------------------------------

void SessionVM::next() {
    if (!m_active || m_index >= static_cast<int>(m_items.size()) - 1) return;
    ++m_index;
    m_holdPhase = "idle";
    bump();
}

void SessionVM::goTo(int index) {
    if (!m_active || index < 0 || index >= static_cast<int>(m_items.size()) || index == m_index) return;
    m_index = index;
    m_holdPhase = "idle";
    bump();
}

void SessionVM::prev() {
    if (!m_active || m_index <= 0) return;
    --m_index;
    m_holdPhase = "idle";
    bump();
}

// ---- done sets -------------------------------------------------------------

void SessionVM::editSet(const QString& id, double weight, int reps, int seconds, int rir) {
    const Id sid = toStd(id);
    if (!findById(m_c->log().sets, sid)) return;
    m_c->change(QStringLiteral("Edit set"), [&](Log& log) {
        StrengthSet* s = findById(log.sets, sid);
        if (!s) return;
        s->weight = std::clamp(weight, 0.0, 2500.0);
        if (s->timed()) s->seconds = std::clamp(seconds, 1, 3600);
        else s->reps = std::clamp(reps, 1, 100);
        s->rir = std::clamp(rir, -1, 10);
        s->updatedAt = m_c->nowMs();
    });
}

void SessionVM::deleteSet(const QString& id) {
    const Id sid = toStd(id);
    if (!findById(m_c->log().sets, sid)) return;
    m_c->change(QStringLiteral("Delete set"), [&](Log& log) {
        if (StrengthSet* s = findById(log.sets, sid)) { s->deleted = true; s->updatedAt = m_c->nowMs(); }
    });
}

// ---- the end ---------------------------------------------------------------

QString SessionVM::finish() {
    if (!m_active) return {};
    int logged = 0;
    for (const StrengthSet& s : m_c->log().sets)
        if (!s.deleted && s.sessionId == m_sessionId) ++logged;
    const Id id = m_sessionId;
    const int minutes = std::max(1, static_cast<int>((m_c->nowMs() - m_startMs + 30000) / 60000));

    m_finishedId = id;
    m_finishedItems = m_items;
    m_finishedCramming = m_situation == "cramming";
    m_active = false;
    m_timer.stop();
    m_holdPhase = "idle";
    m_restEnds = m_restTotal = 0;

    m_c->changeQuietly([&](Log& log) {
        Session* s = findById(log.sessions, id);
        if (!s) return;
        if (logged == 0) s->deleted = true;      // nothing done: no empty session in the log
        else s->minutes = minutes;
        s->updatedAt = m_c->nowMs();
    });
    m_sessionId.clear();
    bump();
    return logged == 0 ? QString() : toQt(id);
}

void SessionVM::discard() {
    if (!m_active) return;
    const Id id = m_sessionId;
    m_active = false;
    m_timer.stop();
    m_holdPhase = "idle";
    m_restEnds = m_restTotal = 0;
    m_sessionId.clear();
    m_c->change(QStringLiteral("Discard session"), [&](Log& log) {
        const qint64 t = m_c->nowMs();
        if (Session* s = findById(log.sessions, id)) { s->deleted = true; s->updatedAt = t; }
        for (StrengthSet& s : log.sets)
            if (!s.deleted && s.sessionId == id) { s.deleted = true; s.updatedAt = t; }
    });
    bump();
}

// ---- review ----------------------------------------------------------------

review::Suggestion SessionVM::suggestionFor(const Id& sessionId) const {
    const Log& log = m_c->log();
    review::Inputs in;
    const std::vector<Id> prs = stats::personalRecords(log);
    for (const StrengthSet& s : log.sets)
        if (!s.deleted && s.sessionId == sessionId) {
            ++in.doneSets;
            if (std::find(prs.begin(), prs.end(), s.id) != prs.end()) ++in.prs;
        }
    if (sessionId == m_finishedId) {
        for (const Item& it : m_finishedItems) {
            in.plannedSets += it.sets;
            int onTarget = 0;
            for (const StrengthSet& s : doneSets(sessionId, it.exerciseId))
                if (it.kind == "hold" ? s.seconds >= it.seconds : s.reps >= it.reps) ++onTarget;
            in.onTargetSets += std::min(onTarget, it.sets);
        }
        in.cramming = m_finishedCramming;
    } else {
        // An older session: the plan is gone, so judge by what was logged.
        in.plannedSets = in.onTargetSets = in.doneSets;
        if (const Session* s = findById(log.sessions, sessionId)) in.cramming = s->situation == "cramming";
    }
    in.examsPause = review::examsPauseOn(log, m_c->today());
    in.lastEnergy = review::lastEnergy(log);
    return review::suggest(in);
}

QVariantMap SessionVM::reviewInfo(const QString& sessionId) const {
    const Id id = toStd(sessionId);
    const Log& log = m_c->log();
    const Session* session = findById(log.sessions, id);
    const std::vector<Id> prs = stats::personalRecords(log);
    int sets = 0, prCount = 0;
    QVariantList exercises;
    QStringList seen;
    std::vector<StrengthSet> mine;
    for (const StrengthSet& s : log.sets)
        if (!s.deleted && s.sessionId == id) mine.push_back(s);
    std::stable_sort(mine.begin(), mine.end(), earlier<StrengthSet>);
    for (const StrengthSet& s : mine) {
        ++sets;
        if (std::find(prs.begin(), prs.end(), s.id) != prs.end()) ++prCount;
        const QString ex = toQt(s.exerciseId);
        if (!seen.contains(ex)) {
            seen << ex;
            exercises << QVariantMap{{"id", ex}, {"name", toQt(m_c->catalog().exerciseName(s.exerciseId))}};
        }
    }
    const review::Suggestion sg = suggestionFor(id);
    return {
        {"sessionId", sessionId}, {"title", session ? toQt(session->title) : QString()},
        {"minutes", session ? session->minutes : 0}, {"sets", sets}, {"prs", prCount}, {"exercises", exercises},
        {"overall", toQt(sg.review.overall)}, {"energy", toQt(sg.review.energy)}, {"joints", toQt(sg.review.joints)},
        {"whyOverall", toQt(sg.whyOverall)}, {"whyEnergy", toQt(sg.whyEnergy)},
    };
}

void SessionVM::saveReview(const QString& sessionId, const QString& overall, const QString& energy,
                           const QString& joints, const QString& note) {
    const Id id = toStd(sessionId);
    const review::Suggestion sg = suggestionFor(id);
    SessionReview r;
    r.date = m_c->today(); r.sessionId = id;
    r.overall = toStd(overall); r.energy = toStd(energy); r.joints = toStd(joints);
    r.note = toStd(note.trimmed());
    r.prefilled = review::keptSuggestions(sg, r.overall, r.energy, r.joints);
    r = m_c->stamped(r);
    m_c->changeQuietly([&](Log& log) {
        // One review per session: saving again replaces the earlier one.
        for (SessionReview& old : log.reviews)
            if (!old.deleted && old.sessionId == id) { old.deleted = true; old.updatedAt = r.updatedAt; }
        log.reviews.push_back(r);
    });
}

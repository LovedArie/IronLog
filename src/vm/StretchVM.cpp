#include "vm/StretchVM.h"

#include <algorithm>
#include <cmath>

#include "core/Body.h"
#include "services/QtConvert.h"

using namespace ironlog;
namespace st = ironlog::stretching;

namespace {

const int kMaxReachCm = 40;
const int kFirstReachCm = 10;   // the steppers' start when there is no measurement yet

QString routineTitle(const Catalog& catalog, const QString& id) {
    if (id == QLatin1String("cooldown")) return QStringLiteral("Cool-down stretch");
    const Routine* r = catalog.routine(id.toStdString());
    return r ? toQt(r->title) : id;
}

QString mmss(qint64 ms) {
    const int s = static_cast<int>(std::ceil(static_cast<double>(ms) / 1000.0));
    return QStringLiteral("%1:%2").arg(s / 60).arg(s % 60, 2, 10, QLatin1Char('0'));
}

} // namespace

StretchVM::StretchVM(QObject* parent) : QObject(parent), m_c(Controller::instance()) {
    Q_ASSERT(m_c);
    m_timer.setInterval(100);
    connect(&m_timer, &QTimer::timeout, this, &StretchVM::tick);
}

StretchVM* StretchVM::create(QQmlEngine*, QJSEngine*) { return new StretchVM; }

// ---------------------------------------------------------------- facts ----

std::vector<std::string> StretchVM::idsOf(const QString& routineId) const {
    return st::routineIds(m_c->log(), m_c->catalog(), routineId.toStdString(), m_c->today());
}

QVariantMap StretchVM::routine(const QString& id) const {
    const std::vector<std::string> ids = idsOf(id);
    QStringList names;
    for (const std::string& s : ids)
        if (const Stretch* x = m_c->catalog().stretch(s)) names << toQt(x->name);
    return {
        {"id", id},
        {"title", routineTitle(m_c->catalog(), id)},
        {"count", static_cast<int>(ids.size())},
        {"minutes", st::routineMinutes(m_c->catalog(), m_c->log().profile, ids)},
        {"doneToday", st::doneOn(m_c->log(), m_c->catalog(), id.toStdString(), m_c->today())},
        {"names", names},
        {"ids", toQt(ids)},
    };
}

QVariantList StretchVM::week() const {
    static const char* const letters = "MTWTFSS";
    const Date today = m_c->today();
    const auto done = st::lastSevenDays(m_c->log(), m_c->catalog(), today);
    QVariantList out;
    for (int i = 0; i < 7; ++i) {
        const QDate d = toQDate(today.addDays(i - 6));
        out << QVariantMap{{"letter", QString(QLatin1Char(letters[d.dayOfWeek() - 1]))},
                           {"on", done[static_cast<std::size_t>(i)]},
                           {"today", i == 6}};
    }
    return out;
}

int StretchVM::morningsThisWeek() const {
    const Date monday = m_c->today().mondayOfWeek();
    int n = 0;
    for (int i = 0; i < 7; ++i)
        if (st::doneOn(m_c->log(), m_c->catalog(), "morning", monday.addDays(i))) ++n;
    return n;
}

QVariantList StretchVM::coolDown() const {
    QVariantList out;
    for (const std::string& id : st::coolDownPicks(m_c->log(), m_c->catalog(), m_c->today()))
        if (const Stretch* x = m_c->catalog().stretch(id))
            out << QVariantMap{{"id", toQt(id)}, {"name", toQt(x->name)}, {"area", toQt(x->area)}};
    return out;
}

QVariantList StretchVM::reachHistory() const {
    QVariantList out;
    for (const st::Reach& r : st::reachHistory(m_c->log()))
        out << QVariantMap{{"date", isoOf(r.date)}, {"right", r.right}, {"left", r.left}};
    return out;
}

int StretchVM::holdOf(const QString& stretchId) const {
    return st::holdOf(m_c->log().profile, stretchId.toStdString());
}

// --------------------------------------------------------------- player ----

const Stretch* StretchVM::current() const {
    if (!m_active || m_index < 0 || m_index >= count()) return nullptr;
    return m_c->catalog().stretch(m_ids[static_cast<std::size_t>(m_index)]);
}

const st::Step* StretchVM::step() const {
    if (m_step < 0 || m_step >= static_cast<int>(m_steps.size())) return nullptr;
    return &m_steps[static_cast<std::size_t>(m_step)];
}

void StretchVM::reset() {
    m_timer.stop();
    m_active = false;
    m_paused = false;
    m_routine.clear();
    m_title.clear();
    m_phase.clear();
    m_ids.clear();
    m_done.clear();
    m_steps.clear();
    m_index = m_step = 0;
    m_endsAt = m_totalMs = m_pausedLeft = m_startedAt = m_endedAt = 0;
    m_reachOffered = m_reachSkip = false;
}

bool StretchVM::start(const QString& routineId) {
    std::vector<std::string> ids = idsOf(routineId);
    ids.erase(std::remove_if(ids.begin(), ids.end(),
                             [this](const std::string& id) { return !m_c->catalog().stretch(id); }),
              ids.end());
    if (ids.empty()) return false;
    reset();
    m_active = true;
    m_routine = routineId;
    m_title = routineTitle(m_c->catalog(), routineId);
    m_ids = std::move(ids);
    m_startedAt = m_c->nowMs();
    m_startMinute = m_c->minuteNow();
    enterStretch(0, true);
    m_timer.start();
    emit changed();
    emit ticked();
    return true;
}

void StretchVM::enterStretch(int index, bool first) {
    m_index = index;
    m_step = 0;
    m_paused = false;
    const Stretch* x = current();
    m_steps = x ? st::stepsFor(*x, hold()) : std::vector<st::Step>{};
    m_endsAt = 0;
    m_totalMs = 0;
    if (m_steps.empty() || m_steps.front().phase == st::Phase::Reps) {
        m_phase = QStringLiteral("reps");
    } else if (first) {
        m_phase = QStringLiteral("ready");
    } else {
        m_phase = QStringLiteral("next");
        m_totalMs = st::kNextSeconds * 1000;
        m_endsAt = m_c->nowMs() + m_totalMs;
    }
}

void StretchVM::enterStep(int stepIndex) {
    m_step = stepIndex;
    const st::Step* s = step();
    if (!s) return;
    m_phase = s->phase == st::Phase::Hold ? QStringLiteral("hold")
            : s->phase == st::Phase::Switch ? QStringLiteral("switch") : QStringLiteral("reps");
    m_totalMs = static_cast<qint64>(s->seconds) * 1000;
    m_endsAt = s->seconds > 0 ? m_c->nowMs() + m_totalMs : 0;
}

void StretchVM::begin() {
    if (!m_active || m_phase != QLatin1String("ready")) return;
    enterStep(0);
    emit cue();
    emit changed();
    emit ticked();
}

void StretchVM::tick() {
    if (!m_active || m_paused || m_endsAt == 0) return;
    if (m_c->nowMs() >= m_endsAt) {
        emit cue();
        if (m_phase == QLatin1String("next")) enterStep(0);
        else if (m_step + 1 < static_cast<int>(m_steps.size())) enterStep(m_step + 1);
        else advance(true);     // moves on by itself after the last side
        emit changed();
    }
    emit ticked();
}

void StretchVM::advance(bool countIt) {
    if (countIt) m_done.push_back(m_ids[static_cast<std::size_t>(m_index)]);
    if (m_index + 1 >= count()) finish();
    else enterStretch(m_index + 1, false);
}

void StretchVM::finish() {
    m_phase = QStringLiteral("done");
    m_paused = false;
    m_endsAt = 0;
    m_endedAt = m_c->nowMs();
    m_timer.stop();
    // The reach test: after the morning routine, once a week (ST-2).
    const Date today = m_c->today();
    m_reachOffered = m_routine == QLatin1String("morning") && st::reachDue(m_c->log(), today);
    m_reachSkip = false;
    const auto last = st::lastReach(m_c->log(), today.addDays(1));
    m_lastRight = last ? last->right : -1;
    m_lastLeft = last ? last->left : -1;
    m_reachRight = last ? last->right : kFirstReachCm;
    m_reachLeft = last ? last->left : kFirstReachCm;
}

void StretchVM::pause() {
    if (!m_active || m_paused || m_endsAt == 0) return;
    m_pausedLeft = std::max<qint64>(0, m_endsAt - m_c->nowMs());
    m_paused = true;
    emit changed();
}

void StretchVM::resume() {
    if (!m_active || !m_paused) return;
    m_endsAt = m_c->nowMs() + m_pausedLeft;
    m_paused = false;
    emit changed();
    emit ticked();
}

QString StretchVM::adjust(int deltaSeconds) {
    const Stretch* x = current();
    if (!x || !x->reps.empty()) return {};
    const int was = hold();
    const int now = st::clampHold(was + deltaSeconds);
    if (now == was)
        return deltaSeconds > 0 ? QStringLiteral("60 s is the longest hold") : QStringLiteral("15 s is the shortest hold");
    const std::string key = st::holdKey(x->id);
    m_c->changeQuietly([&](Log& log) {
        log.profile.kv[key] = std::to_string(now);
        log.profile.updatedAt = m_c->nowMs();
    });
    for (st::Step& s : m_steps)
        if (s.phase == st::Phase::Hold) s.seconds = now;
    if (m_phase == QLatin1String("hold")) {
        const qint64 delta = static_cast<qint64>(now - was) * 1000;
        m_totalMs = static_cast<qint64>(now) * 1000;
        if (m_paused) m_pausedLeft = std::max<qint64>(1000, m_pausedLeft + delta);
        else m_endsAt = std::max(m_c->nowMs() + 1000, m_endsAt + delta);
    }
    emit changed();
    emit ticked();
    return QStringLiteral("%1: %2 s%3 — remembered").arg(toQt(x->name)).arg(now)
        .arg(x->sides.size() > 1 ? QStringLiteral(" per side") : QString());
}

void StretchVM::skip() {
    if (!m_active || m_phase == QLatin1String("done")) return;
    advance(false);
    emit changed();
    emit ticked();
}

void StretchVM::doneReps() {
    if (!m_active || m_phase != QLatin1String("reps")) return;
    advance(true);
    if (m_phase == QLatin1String("done")) emit cue();
    emit changed();
    emit ticked();
}

int StretchVM::minutes() const {
    if (!m_active) return 0;
    const qint64 end = m_endedAt ? m_endedAt : m_c->nowMs();
    return std::max(1, static_cast<int>(std::llround(static_cast<double>(end - m_startedAt) / 60000.0)));
}

void StretchVM::setReach(const QString& side, int cm) {
    cm = std::clamp(cm, 0, kMaxReachCm);
    if (side == QLatin1String("right")) m_reachRight = cm;
    else m_reachLeft = cm;
    m_reachSkip = false;
    emit changed();
}

void StretchVM::setReachSkip(bool skip) {
    if (m_reachSkip == skip) return;
    m_reachSkip = skip;
    emit changed();
}

void StretchVM::writeEntry(bool withReach) {
    MobilityEntry m;
    m.date = m_c->today();
    m.minute = m_startMinute;
    m.routineId = m_routine.toStdString();
    m.minutes = minutes();
    for (const std::string& id : m_done) {
        const Stretch* x = m_c->catalog().stretch(id);
        m.holds[id] = x && x->reps.empty() ? st::holdOf(m_c->log().profile, id) : 0;   // 0 = rep-based
    }
    if (withReach) {
        m.reachRight = m_reachRight;
        m.reachLeft = m_reachLeft;
    }
    m_c->change(m_title, [&](Log& log) { log.mobility.push_back(m_c->stamped(m)); });
}

QString StretchVM::save() {
    if (!m_active || m_phase != QLatin1String("done")) return {};
    const bool withReach = m_reachOffered && !m_reachSkip;
    const QString title = m_title;
    QString text;
    if (m_done.empty() && !withReach) {
        text = title + QStringLiteral(" · nothing to save");
    } else {
        const int gained = xp();
        writeEntry(withReach);
        text = title + QStringLiteral(" saved");
        if (gameOn(m_c->log()) && !m_done.empty()) text += QStringLiteral(" · +%1 Mobility XP").arg(gained);
    }
    reset();
    emit changed();
    emit ticked();
    return text;
}

QString StretchVM::stop() {
    if (!m_active) return {};
    if (m_phase == QLatin1String("done")) return save();
    const QString text = QStringLiteral("%1 stopped · %2 of %3 done").arg(m_title).arg(doneCount()).arg(count());
    m_endedAt = m_c->nowMs();
    if (!m_done.empty()) writeEntry(false);   // what was done is still logged
    reset();
    emit changed();
    emit ticked();
    return text;
}

// ------------------------------------------------------------ properties ----

QVariantMap StretchVM::stretch() const {
    const Stretch* x = current();
    if (!x) return {};
    QString cue;
    if (x->kneeling && body::currentState(m_c->log(), m_c->today()).at(Joint::Knee).limited)
        cue = QStringLiteral("Pad your knee (folded mat), or skip the kneeling part");
    return {{"id", toQt(x->id)}, {"name", toQt(x->name)}, {"area", toQt(x->area)}, {"how", toQt(x->how)},
            {"tight", x->tight}, {"reps", toQt(x->reps)}, {"picture", toQt(x->picture)},
            {"sides", toQt(x->sides)}, {"cue", cue}};
}

QVariantList StretchVM::list() const {
    QVariantList out;
    if (!m_active) return out;
    for (const std::string& id : m_ids) {
        const Stretch* x = m_c->catalog().stretch(id);
        if (!x) continue;
        out << QVariantMap{{"name", toQt(x->name)}, {"area", toQt(x->area)},
                           {"done", std::find(m_done.begin(), m_done.end(), id) != m_done.end()}};
    }
    return out;
}

QString StretchVM::nextName() const {
    if (!m_active || m_index + 1 >= count()) return {};
    const Stretch* x = m_c->catalog().stretch(m_ids[static_cast<std::size_t>(m_index + 1)]);
    return x ? toQt(x->name) : QString();
}

int StretchVM::side() const {
    if (m_phase == QLatin1String("ready") || m_phase == QLatin1String("next")) return 0;
    const st::Step* s = step();
    return s ? s->side : 0;
}

int StretchVM::sideCount() const {
    const Stretch* x = current();
    return x ? static_cast<int>(x->sides.size()) : 0;
}

QString StretchVM::sideLabel() const {
    const Stretch* x = current();
    if (!x) return {};
    if (m_phase == QLatin1String("next")) return QStringLiteral("Get into position");
    if (m_phase == QLatin1String("ready")) return x->sides.empty() ? QString() : toQt(x->sides.front());
    const st::Step* s = step();
    return s ? toQt(s->label) : QString();
}

int StretchVM::hold() const {
    const Stretch* x = current();
    return x ? st::holdOf(m_c->log().profile, x->id) : st::kDefaultHold;
}

QString StretchVM::detail() const {
    const Stretch* x = current();
    if (!x) return {};
    if (m_phase == QLatin1String("reps")) return QStringLiteral("Slow and smooth — tap Done when finished");
    QString out;
    if (sideCount() > 1) out = QStringLiteral("side %1 of %2 · ").arg(side() + 1).arg(sideCount());
    out += QStringLiteral("hold %1 s").arg(hold());
    if (x->tight) out += QStringLiteral(" · tight spot: work up to 60 s");
    return out;
}

int StretchVM::remainingMs() const {
    if (!m_active || m_endsAt == 0) return 0;
    if (m_paused) return static_cast<int>(m_pausedLeft);
    return static_cast<int>(std::max<qint64>(0, m_endsAt - m_c->nowMs()));
}

double StretchVM::progress() const {
    if (m_phase == QLatin1String("ready")) return 1.0;
    if (m_totalMs <= 0) return 0.0;
    return std::clamp(static_cast<double>(remainingMs()) / static_cast<double>(m_totalMs), 0.0, 1.0);
}

QString StretchVM::bigText() const {
    if (m_phase == QLatin1String("ready")) return mmss(static_cast<qint64>(hold()) * 1000);
    if (m_phase == QLatin1String("hold")) return mmss(remainingMs());
    if (m_phase == QLatin1String("switch") || m_phase == QLatin1String("next"))
        return QString::number(static_cast<int>(std::ceil(remainingMs() / 1000.0)));
    return {};
}

#include "vm/CardioVM.h"

#include <algorithm>
#include <cmath>

#include "core/Body.h"
#include "core/Rules.h"
#include "services/Programs.h"
#include "services/QtConvert.h"
#include "services/RuleBook.h"
#include "vm/Prefs.h"

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

using namespace ironlog;

namespace {

QString clock(qint64 ms) {
    const qint64 s = std::max<qint64>(0, (ms + 999) / 1000);   // round up: "0:01" until it is really over
    return QStringLiteral("%1:%2").arg(s / 60).arg(s % 60, 2, 10, QLatin1Char('0'));
}

QString percent(double incline) { return QString::number(std::round(incline * 10.0) / 10.0) + QStringLiteral(" %"); }

QString kvNumber(double v) { return QString::number(v, 'f', 3); }

const char* answerText(const QString& a) {
    return a == "harder" ? "Yes, harder" : a == "hard" ? "Too hard" : "That's it";
}

int partIndex(const cardio::Walk& walk, const cardio::Where& w) {
    return std::clamp(w.part, 0, std::max(0, static_cast<int>(walk.parts.size()) - 1));
}

} // namespace

CardioVM::CardioVM(QObject* parent) : QObject(parent), m_c(Controller::instance()) {
    Q_ASSERT(m_c);
    m_timer.setInterval(250);
    connect(&m_timer, &QTimer::timeout, this, &CardioVM::onTick);
}

CardioVM* CardioVM::create(QQmlEngine*, QJSEngine*) { return new CardioVM; }

void CardioVM::bump() { ++m_tick; emit tickChanged(); }

void CardioVM::beep() const {
    if (!Prefs::instance()->sounds()) return;
#ifdef Q_OS_WIN
    MessageBeep(MB_OK);   // phones: a bundled sound + a buzz (backlog I4)
#endif
}

QString CardioVM::speedText(double kmh) const {
    if (m_c->log().profile.units == Unit::Kg) return QStringLiteral("%1 km/h").arg(kmh, 0, 'f', 1);
    return QStringLiteral("%1 mph").arg(kmh / cardio::kMphToKmh, 0, 'f', 1);
}

QString CardioVM::title() const { return m_walk.intervals ? QStringLiteral("Interval walk") : QStringLiteral("Zone 2 walk"); }

// ---- the program -------------------------------------------------------------

QVariantMap CardioVM::program() const {
    const Log& log = m_c->log();
    const Date today = m_c->today();
    const cardio::Base base = cardio::baseOf(log.profile);
    const QStringList why = {
        QStringLiteral("Easy walks you can talk through (zone 2) build stamina with little strain on joints."),
        QStringLiteral("Your own talk test sets the pace, not a table for someone else."),
        QStringLiteral("One change every 2 weeks: first minutes up to 40, then speed, then incline. Never two at once."),
        QStringLiteral("Every walk adds 5 easy minutes before and after."),
    };
    QVariantMap out{{"hasBase", base.valid}, {"why", why}, {"railTip", !cardio::anyWalkSaved(log)}};
    if (!base.valid) return out;

    const int week = cardio::weekOf(base, today);
    const int idx = cardio::stepIndexOf(week);
    const int first = std::max(0, idx - 2);
    const std::vector<cardio::Step> steps = cardio::steps(base, first + 4);
    const cardio::Step& now = steps[static_cast<std::size_t>(idx)];
    const bool metric = log.profile.units == Unit::Kg;

    const auto changeText = [&](cardio::Change c) -> QString {
        switch (c) {
        case cardio::Change::Minutes: return QStringLiteral("+5 min");
        case cardio::Change::Speed: return metric ? QStringLiteral("+0.3 km/h") : QStringLiteral("+0.2 mph");
        case cardio::Change::Incline: return QStringLiteral("+1 %");
        case cardio::Change::Baseline: break;
        }
        return QStringLiteral("talk test");
    };

    QVariantList rows;
    for (int i = first; i < first + 4; ++i) {
        const cardio::Step& s = steps[static_cast<std::size_t>(i)];
        rows << QVariantMap{{"weeks", QStringLiteral("%1–%2").arg(s.firstWeek).arg(s.lastWeek)},
                            {"minutes", QStringLiteral("%1′").arg(s.minutes)},
                            {"speed", speedText(s.speedKmh)}, {"incline", percent(s.incline)},
                            {"change", i == 0 ? QStringLiteral("talk test") : changeText(s.change)},
                            {"current", i == idx}};
    }

    int perWeek = Programs::instance().of(log).count("cardio");
    if (perWeek <= 0) perWeek = 2;
    const int doneThisWeek = cardio::walksInWeek(log, today);

    const bool sameAsTest = std::fabs(now.speedKmh - base.speedKmh) < 1e-6 && std::fabs(now.incline - base.incline) < 1e-6;
    const QString tested = dayMonthLabel(base.tested).section(' ', 1);   // "26 Oct"
    const QString built = sameAsTest
        ? QStringLiteral("Built from your talk test (%1): %2 at %3. Each walk adds 5 min easy before and after.")
              .arg(tested, speedText(base.speedKmh), percent(base.incline))
        : QStringLiteral("Built from your talk test (%1). Each walk adds 5 min easy before and after.").arg(tested);

    const cardio::Step next = cardio::steps(base, idx + 2).back();
    const rules::Result r = rules::evaluate(log, log.profile, m_c->catalog(), RuleBook::instance(), today);
    const auto kv = [&](const char* key) {
        const auto it = log.profile.kv.find(key);
        return it == log.profile.kv.end() ? std::string() : it->second;
    };
    const bool intervalsOn = kv("intervals.on") == "1";
    const QString intervals = intervalsOn ? QStringLiteral("✓ once a week")
                            : r.passed("intervals") ? QStringLiteral("offered on Today")
                            : QStringLiteral("after week %1").arg(cardio::kIntervalsAfterWeek);
    const QString jogging = kv("jogging.on") == "1"
            ? QStringLiteral("✓ You said yes: 1 min easy jog + 4 min walk, in one walk a week")
        : cardio::impactBlocked(body::currentState(log, today))
            ? QStringLiteral("Not offered yet: a joint limitation keeps impact out")
        : r.passed("jogging") ? QStringLiteral("Offered on Today")
        : QStringLiteral("Offered after 2 weeks at 40 min and 8 pain-free weeks");

    const bool intervalWalk = cardio::intervalWalkDue(log, today);
    const int total = now.minutes + 2 * cardio::kEasyMinutes;
    out.insert({
        {"week", week},
        {"heading", QStringLiteral("Week %1 · %2 walks a week").arg(week).arg(perWeek)},
        {"built", built},
        {"rows", rows},
        {"caption", QStringLiteral("▶ = this week. Main is the main block. One change every 2 weeks: minutes up to %1, then speed, then incline.").arg(cardio::kMaxMinutes)},
        {"next", QStringLiteral("%1 · week %2").arg(changeText(next.change)).arg(next.firstWeek)},
        {"intervals", intervals},
        {"jogging", jogging},
        {"walkTitle", intervalWalk ? QStringLiteral("Interval walk") : QStringLiteral("Zone 2 walk")},
        {"walkMinutes", total},
        {"startText", QStringLiteral("▶  START TODAY'S %1 · %2′").arg(intervalWalk ? "INTERVAL WALK" : "WALK").arg(total)},
        {"weekLine", QStringLiteral("%1 of %2 walks done this week").arg(doneThisWeek).arg(perWeek)},
    });
    return out;
}

// ---- the walk ----------------------------------------------------------------

qint64 CardioVM::elapsed() const {
    if (!m_on) return 0;
    if (m_doneAt >= 0) return m_doneAt;
    return (m_pausedAt ? m_pausedAt : m_c->nowMs()) - m_start - m_pausedMs + m_skipMs;
}

cardio::Where CardioVM::where() const { return cardio::whereAt(m_walk, elapsed()); }

int CardioVM::doneMinutes() const {
    return std::max(1, static_cast<int>(std::lround(static_cast<double>(elapsed()) / 60000.0)));
}

void CardioVM::syncTimer() {
    const bool walking = m_on && m_doneAt < 0 && m_pausedAt == 0;
    const bool talking = m_talkOn && m_talkAnswers.size() < cardio::kTalkQuestions;
    if (walking || talking) { if (!m_timer.isActive()) m_timer.start(); }
    else m_timer.stop();
}

void CardioVM::onTick() {
    if (m_on && m_doneAt < 0 && m_pausedAt == 0) {
        const cardio::Where w = where();
        if (w.finished) {
            m_doneAt = m_walk.totalMinutes() * 60000LL;   // the cool-down ended: the done screen
            beep();
            syncTimer();
        } else if (cardio::changed(m_last, w)) {
            beep();                                        // a new part or a new interval phase
        }
        m_last = w;
    }
    if (m_talkOn && m_talkAnswers.size() < cardio::kTalkQuestions) {
        const bool asking = talkElapsed() >= (m_talkAnswers.size() + 1) * cardio::kTalkQuestionEvery * 60000LL;
        if (asking && !m_talkAsked) beep();
        m_talkAsked = asking;
    }
    bump();
}

void CardioVM::start() {
    if (m_on) return;
    const Log& log = m_c->log();
    const cardio::Base base = cardio::baseOf(log.profile);
    if (!base.valid) return;
    m_week = cardio::weekOf(base, m_c->today());
    m_walk = cardio::walkFor(cardio::stepFor(base, m_week), cardio::intervalWalkDue(log, m_c->today()));
    m_start = m_c->nowMs();
    m_pausedAt = m_pausedMs = m_skipMs = 0;
    m_doneAt = -1;
    std::fill(std::begin(m_adjSpeed), std::end(m_adjSpeed), 0.0);
    std::fill(std::begin(m_adjIncline), std::end(m_adjIncline), 0.0);
    m_feel = QStringLiteral("right");
    m_on = true;
    m_last = where();
    emit activeChanged();
    syncTimer();
    bump();
}

QVariantMap CardioVM::state() const {
    if (!m_on) return {{"active", false}, {"finished", false}, {"parts", QVariantList()}, {"interval", QVariantMap{{"on", false}}}};
    const cardio::Where w = where();
    const bool finished = m_doneAt >= 0 || w.finished;
    const int p = partIndex(m_walk, w);
    const cardio::Segment& part = m_walk.parts[static_cast<std::size_t>(p)];

    QVariantList parts;
    for (int i = 0; i < static_cast<int>(m_walk.parts.size()); ++i) {
        const cardio::Segment& s = m_walk.parts[static_cast<std::size_t>(i)];
        const bool done = finished || i < w.part, now = !finished && i == w.part;
        parts << QVariantMap{{"label", QStringLiteral("%1%2 · %3′").arg(done ? "✓ " : now ? "● " : "", toQt(s.name)).arg(s.minutes)},
                             {"now", now}, {"done", done}};
    }

    const bool main = part.name == "Main";
    const QString coach = main && w.fast ? QStringLiteral("Breathing hard is fine for this minute.")
                        : main ? QStringLiteral("Talk test: you can talk, but not sing.")
                        : QStringLiteral("Easy pace: let your breathing settle.");
    const QVariantMap interval{
        {"on", w.inInterval && !finished}, {"fast", w.fast}, {"n", w.interval}, {"of", cardio::kIntervals},
        {"leftMs", w.intervalLeftMs},
        {"title", w.fast ? QStringLiteral("▲ Faster now — 1 min") : QStringLiteral("Easy — 2 min")}};

    const cardio::Segment& mainPart = m_walk.parts[1];
    const int minutes = doneMinutes();
    return {
        {"active", true}, {"title", title()}, {"week", m_week},
        {"paused", m_pausedAt != 0 && !finished}, {"finished", finished},
        {"parts", parts}, {"partName", toQt(part.name)},
        {"leftMs", w.leftMs}, {"elapsedMs", elapsed()}, {"interval", interval},
        {"speedKmh", std::max(0.1, cardio::speedAt(m_walk, w) + m_adjSpeed[p])},
        {"incline", std::max(0.0, cardio::inclineAt(m_walk, w) + m_adjIncline[p])},
        {"coach", coach},
        {"railTip", !cardio::anyWalkSaved(m_c->log()) && part.name != "Cool-down"},
        // the done screen
        {"minutes", minutes},
        {"mainSpeedKmh", std::max(0.1, mainPart.speedKmh + m_adjSpeed[1])},
        {"mainIncline", std::max(0.0, mainPart.incline + m_adjIncline[1])},
        {"xp", minutes * cardio::xpPerMinute(m_walk.intervals)},
        {"askFeel", m_week <= cardio::kFeelWeeks}, {"feel", m_feel},
    };
}

QString CardioVM::miniText() const {
    if (!m_on) return {};
    const cardio::Where w = where();
    if (m_doneAt >= 0 || w.finished) return title() + QStringLiteral(" · done — tap to save");
    const QString part = toQt(m_walk.parts[static_cast<std::size_t>(partIndex(m_walk, w))].name);
    if (m_pausedAt) return QStringLiteral("%1 · %2 · paused").arg(title(), part);
    return QStringLiteral("%1 · %2 · %3 left").arg(title(), part, clock(w.leftMs));
}

void CardioVM::adjustSpeed(int direction) {
    if (!m_on || m_doneAt >= 0) return;
    const double step = m_c->log().profile.units == Unit::Kg ? 0.1 : 0.1 * cardio::kMphToKmh;
    const cardio::Where w = where();
    const int p = partIndex(m_walk, w);
    if (cardio::speedAt(m_walk, w) + m_adjSpeed[p] + direction * step < step) return;
    m_adjSpeed[p] += direction * step;
    bump();
}

void CardioVM::adjustIncline(int direction) {
    if (!m_on || m_doneAt >= 0) return;
    const cardio::Where w = where();
    const int p = partIndex(m_walk, w);
    const double next = cardio::inclineAt(m_walk, w) + m_adjIncline[p] + direction;
    if (next < 0.0 || next > 15.0) return;
    m_adjIncline[p] += direction;
    bump();
}

void CardioVM::pause() {
    if (!m_on || m_pausedAt || m_doneAt >= 0) return;
    m_pausedAt = m_c->nowMs();
    syncTimer();
    bump();
}

void CardioVM::resume() {
    if (!m_on || !m_pausedAt) return;
    m_pausedMs += m_c->nowMs() - m_pausedAt;
    m_pausedAt = 0;
    syncTimer();
    bump();
}

void CardioVM::finish() {
    if (!m_on || m_doneAt >= 0) return;
    m_doneAt = std::min<qint64>(elapsed(), m_walk.totalMinutes() * 60000LL);
    syncTimer();
    bump();
}

void CardioVM::setFeel(const QString& feel) {
    if (feel != "easy" && feel != "right" && feel != "hard") return;
    m_feel = feel;
    bump();
}

void CardioVM::skip(int seconds) {
    if (!m_on || m_doneAt >= 0) return;
    m_skipMs += seconds * 1000LL;
    onTick();
}

QString CardioVM::save() {
    if (!m_on) return {};
    if (m_doneAt < 0) finish();
    const QVariantMap st = state();
    const int minutes = st.value("minutes").toInt();
    const bool askFeel = st.value("askFeel").toBool();
    const QString name = title();

    Session s;
    s.date = m_c->today();
    s.minute = std::max(0, m_c->minuteNow() - minutes);
    s.title = name.toStdString();
    s.kind = "cardio";
    s.minutes = minutes;
    s.situation = "normal";
    s = m_c->stamped(s);

    CardioEntry c;
    c.date = s.date;
    c.minute = s.minute;
    c.sessionId = s.id;
    c.kind = "treadmill";
    c.minutes = minutes;
    c.speedKmh = st.value("mainSpeedKmh").toDouble();
    c.incline = st.value("mainIncline").toDouble();
    c.zone = m_walk.intervals ? "intervals" : "zone2";
    c.feel = askFeel ? m_feel.toStdString() : std::string();
    c = m_c->stamped(c);

    const qint64 now = m_c->nowMs();
    m_c->change(name, [&](Log& log) {
        log.sessions.push_back(s);
        log.cardio.push_back(c);
        // Weeks 1–2: "Too easy / Too hard" moves the next walk one speed step.
        if (askFeel && c.feel != "right") {
            const cardio::Base base = cardio::baseOf(log.profile);
            if (base.valid) {
                log.profile.kv["cardio.speedKmh"] = kvNumber(cardio::adjustForFeel(base.speedKmh, c.feel)).toStdString();
                log.profile.updatedAt = now;
            }
        }
    });

    QString snack = QStringLiteral("Saved: %1, %2 min").arg(name).arg(minutes);
    if (gameOn(m_c->log())) snack += QStringLiteral(" · +%1 Stamina XP").arg(st.value("xp").toInt());
    discard();
    return snack;
}

void CardioVM::discard() {
    if (!m_on) return;
    m_on = false;
    m_doneAt = -1;
    m_pausedAt = 0;
    syncTimer();
    emit activeChanged();
    bump();
}

// ---- the talk test -------------------------------------------------------------

QVariantMap CardioVM::talkDefaults() const {
    const Log& log = m_c->log();
    const cardio::Base base = cardio::baseOf(log.profile);
    const bool metric = log.profile.units == Unit::Kg;
    const double step = metric ? 0.1 : 0.1 * cardio::kMphToKmh;
    if (!base.valid)   // a gentle default; the user sets both before the start
        return {{"first", true}, {"speedKmh", 2.5 * cardio::kMphToKmh}, {"incline", 1.0}, {"speedStep", step}};
    const cardio::Step now = cardio::stepFor(base, cardio::weekOf(base, m_c->today()));
    return {{"first", false},
            {"speedKmh", std::max(cardio::kSpeedStep, now.speedKmh - 0.3 * cardio::kMphToKmh)},
            {"incline", now.incline}, {"speedStep", step}};
}

qint64 CardioVM::talkElapsed() const {
    if (!m_talkOn) return 0;
    return std::min<qint64>(m_c->nowMs() - m_talkStart + m_talkSkip, cardio::kTalkMinutes * 60000LL);
}

void CardioVM::talkStart(double speedKmh, double incline) {
    m_talkOn = true;
    m_talkStart = m_c->nowMs();
    m_talkSkip = 0;
    m_talkSpeed = std::max(cardio::kSpeedStep, speedKmh);
    m_talkIncline = std::clamp(incline, 0.0, 15.0);
    m_talkAnswers.clear();
    m_talkAsked = false;
    emit activeChanged();
    syncTimer();
    bump();
}

QVariantMap CardioVM::talkState() const {
    const cardio::Base base = cardio::baseOf(m_c->log().profile);
    const int week = std::max(1, cardio::weekOf(base, m_c->today()));
    if (!m_talkOn) return {{"phase", "idle"}, {"week", week}, {"answers", QVariantList()}};
    const int answered = static_cast<int>(m_talkAnswers.size());
    const bool result = answered >= cardio::kTalkQuestions;
    const qint64 el = talkElapsed();
    QVariantList answers;
    for (int i = 0; i < answered; ++i)
        answers << QVariantMap{{"at", QStringLiteral("%1:00").arg((i + 1) * cardio::kTalkQuestionEvery)},
                               {"text", QString::fromLatin1(answerText(m_talkAnswers[i]))}};
    return {
        {"phase", result ? "result" : "run"}, {"week", week},
        {"elapsedMs", el}, {"totalMs", cardio::kTalkMinutes * 60000},
        {"asking", !result && el >= (answered + 1) * cardio::kTalkQuestionEvery * 60000LL},
        {"question", std::min(cardio::kTalkQuestions, answered + 1)}, {"of", cardio::kTalkQuestions},
        {"nextAt", QStringLiteral("%1:00").arg((answered + 1) * cardio::kTalkQuestionEvery)},
        {"speedKmh", m_talkSpeed}, {"incline", m_talkIncline}, {"answers", answers},
    };
}

void CardioVM::talkAnswer(const QString& answer) {
    if (!talkState().value("asking").toBool()) return;
    m_talkSpeed = cardio::adjustForTalk(m_talkSpeed, answer.toStdString());
    m_talkAnswers << answer;
    m_talkAsked = false;
    syncTimer();
    bump();
}

QString CardioVM::talkSave() {
    if (!m_talkOn || m_talkAnswers.size() < cardio::kTalkQuestions) return {};
    const Date today = m_c->today();
    const double speed = m_talkSpeed, incline = m_talkIncline;
    const qint64 now = m_c->nowMs();
    m_c->change(QStringLiteral("Talk test"), [&](Log& log) {
        auto& kv = log.profile.kv;
        const cardio::Base base = cardio::baseOf(log.profile);
        if (!base.valid) {
            // The first test: week 1 starts today.
            kv["cardio.speedKmh"] = kvNumber(speed).toStdString();
            kv["cardio.incline"] = kvNumber(incline).toStdString();
            kv["cardio.baseDate"] = today.toIso();
        } else {
            // A redo keeps the week (CP-3). The table has added speed steps since
            // week 1, so store the base that makes THIS week's pace the new result.
            const cardio::Step step = cardio::stepFor(base, cardio::weekOf(base, today));
            const double added = step.speedKmh - base.speedKmh;
            kv["cardio.speedKmh"] = kvNumber(std::max(cardio::kSpeedStep, speed - added)).toStdString();
        }
        kv["cardio.testDate"] = today.toIso();
        log.profile.updatedAt = now;
    });
    const QString snack = QStringLiteral("Easy pace saved: %1 at %2 · from your next walk").arg(speedText(speed), percent(incline));
    talkStop();
    return snack;
}

void CardioVM::talkStop() {
    if (!m_talkOn) return;
    m_talkOn = false;
    m_talkAnswers.clear();
    syncTimer();
    emit activeChanged();
    bump();
}

void CardioVM::talkSkip(int seconds) {
    if (!m_talkOn) return;
    m_talkSkip += seconds * 1000LL;
    onTick();
}

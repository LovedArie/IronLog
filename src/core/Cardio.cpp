#include "core/Cardio.h"

#include <algorithm>
#include <cstdlib>

namespace ironlog::cardio {

namespace {

double number(const Profile& p, const char* key, double fallback) {
    const auto it = p.kv.find(key);
    if (it == p.kv.end() || it->second.empty()) return fallback;
    char* end = nullptr;
    const double v = std::strtod(it->second.c_str(), &end);
    return end == it->second.c_str() ? fallback : v;
}

bool isWalk(const CardioEntry& c) {
    return !c.deleted && (c.kind == "treadmill" || c.kind == "walk");
}

} // namespace

Base baseOf(const Profile& p) {
    Base b;
    b.speedKmh = number(p, "cardio.speedKmh", 0.0);
    b.incline = number(p, "cardio.incline", 0.0);
    const auto it = p.kv.find("cardio.baseDate");
    const auto start = it == p.kv.end() ? std::nullopt : Date::fromIso(it->second);
    if (b.speedKmh <= 0.0 || !start) return b;
    b.valid = true;
    b.start = *start;
    const auto t = p.kv.find("cardio.testDate");
    const auto tested = t == p.kv.end() ? std::nullopt : Date::fromIso(t->second);
    b.tested = tested ? *tested : b.start;
    return b;
}

std::vector<Step> steps(const Base& base, int count) {
    std::vector<Step> out;
    Step s;
    s.speedKmh = base.speedKmh;
    s.incline = base.incline;
    int turn = 0;
    for (int i = 0; i < count; ++i) {
        if (i > 0) {
            // ONE change per step (P10).
            if (s.minutes < kMaxMinutes) { s.minutes += 5; s.change = Change::Minutes; }
            else if (turn++ % 2 == 0) { s.speedKmh += kSpeedStep; s.change = Change::Speed; }
            else { s.incline += 1.0; s.change = Change::Incline; }
        }
        s.firstWeek = i * kStepWeeks + 1;
        s.lastWeek = s.firstWeek + kStepWeeks - 1;
        out.push_back(s);
    }
    return out;
}

int weekOf(const Base& base, Date today) {
    if (!base.valid) return 0;
    const long days = today.toDayNumber() - base.start.toDayNumber();
    return days < 0 ? 1 : static_cast<int>(days / 7) + 1;
}

int stepIndexOf(int week) { return week < 1 ? 0 : (week - 1) / kStepWeeks; }

Step stepFor(const Base& base, int week) {
    const int i = stepIndexOf(week);
    return steps(base, i + 1).back();
}

double adjustForFeel(double speedKmh, const std::string& feel) {
    if (feel == "easy") return speedKmh + kSpeedStep;
    if (feel == "hard") return std::max(kSpeedStep, speedKmh - kSpeedStep);
    return speedKmh;
}

double adjustForTalk(double speedKmh, const std::string& answer) {
    if (answer == "harder") return speedKmh + kSpeedStep;
    if (answer == "hard") return std::max(kSpeedStep, speedKmh - kSpeedStep);
    return speedKmh;
}

int Walk::totalMinutes() const {
    int n = 0;
    for (const Segment& s : parts) n += s.minutes;
    return n;
}

Walk walkFor(const Step& step, bool intervals) {
    const double easySpeed = std::max(kSpeedStep, step.speedKmh - kWarmupSlower);
    const double easyIncline = std::max(0.0, step.incline - kWarmupFlatter);
    Walk w;
    w.intervals = intervals;
    w.parts = {{"Warm-up", kEasyMinutes, easySpeed, easyIncline},
               {"Main", step.minutes, step.speedKmh, step.incline},
               {"Cool-down", kEasyMinutes, easySpeed, easyIncline}};
    return w;
}

Where whereAt(const Walk& walk, long long elapsedMs) {
    Where w;
    long long acc = 0;
    const long long t = std::max(0LL, elapsedMs);
    for (std::size_t i = 0; i < walk.parts.size(); ++i) {
        const long long len = walk.parts[i].minutes * 60000LL;
        if (t < acc + len) {
            const long long into = t - acc;
            w.part = static_cast<int>(i);
            w.leftMs = len - into;
            const long long block = kIntervals * 3 * 60000LL;   // 18 min
            if (walk.intervals && walk.parts[i].name == "Main" && into < block) {
                const long long inRound = into % 180000LL;
                w.inInterval = true;
                w.interval = static_cast<int>(into / 180000LL) + 1;
                w.fast = inRound < 60000LL;
                w.intervalLeftMs = w.fast ? 60000LL - inRound : 180000LL - inRound;
            }
            return w;
        }
        acc += len;
    }
    w.part = static_cast<int>(walk.parts.size());
    w.finished = true;
    return w;
}

double speedAt(const Walk& walk, const Where& w) {
    if (walk.parts.empty()) return 0.0;
    const std::size_t i = std::min(static_cast<std::size_t>(w.part), walk.parts.size() - 1);
    return walk.parts[i].speedKmh + (w.fast ? kIntervalFaster : 0.0);
}

double inclineAt(const Walk& walk, const Where& w) {
    if (walk.parts.empty()) return 0.0;
    return walk.parts[std::min(static_cast<std::size_t>(w.part), walk.parts.size() - 1)].incline;
}

bool changed(const Where& a, const Where& b) {
    return a.part != b.part || a.inInterval != b.inInterval || a.fast != b.fast || a.interval != b.interval;
}

int walksInWeek(const Log& log, Date anyDay) {
    const Date monday = anyDay.mondayOfWeek();
    const Date sunday = monday.addDays(6);
    int n = 0;
    for (const CardioEntry& c : log.cardio)
        if (isWalk(c) && c.date >= monday && c.date <= sunday) ++n;
    return n;
}

bool intervalWalkDue(const Log& log, Date today) {
    const auto it = log.profile.kv.find("intervals.on");
    if (it == log.profile.kv.end() || it->second != "1") return false;
    const Date monday = today.mondayOfWeek();
    const Date sunday = monday.addDays(6);
    for (const CardioEntry& c : log.cardio)
        if (isWalk(c) && c.zone == "intervals" && c.date >= monday && c.date <= sunday) return false;
    return true;
}

bool impactBlocked(const body::State& s) {
    for (Joint j : {Joint::Knee, Joint::Ankle, Joint::Hip, Joint::LowerBack}) {
        const body::JointState& js = s.at(j);
        if (js.redFlag || (js.limited && js.stage < body::kMaxStage)) return true;
    }
    return false;
}

bool anyWalkSaved(const Log& log) {
    return std::any_of(log.cardio.begin(), log.cardio.end(), isWalk);
}

} // namespace ironlog::cardio

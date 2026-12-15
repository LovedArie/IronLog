#include "core/Game.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>

#include "core/Stats.h"

namespace ironlog::game {

namespace {

const Balance kBalance{};

std::size_t idx(Skill s) { return static_cast<std::size_t>(s); }

struct Event {
    Date date;
    int minute = 0;
    Skill skill = Skill::Arms;
    int xp = 0;
    const Id* sessionId = nullptr;   // points into the log; may be null
};

bool earlierEvent(const Event& a, const Event& b) {
    if (a.date != b.date) return a.date < b.date;
    return a.minute < b.minute;
}

Skill skillOfTest(const std::string& testId) {
    if (testId.rfind("reach", 0) == 0) return Skill::Mobility;
    if (testId.rfind("balance", 0) == 0) return Skill::Legs;
    return Skill::Stamina;
}

// The other skills a set helps: every muscle's skill, minus the main one.
std::set<Skill> helpedSkills(const Exercise& e) {
    std::set<Skill> helped;
    for (const std::string& m : e.mainMuscles) helped.insert(skillOfMuscle(m));
    for (const std::string& m : e.helperMuscles) helped.insert(skillOfMuscle(m));
    helped.erase(e.skill);
    return helped;
}

// Every XP-earning thing in the log, oldest first. Pain reports, red flags
// and skipped exercises earn nothing: pain is never rewarded.
std::vector<Event> events(const Log& log, const Catalog& catalog, Date today) {
    std::vector<Event> out;
    const std::vector<Id> prIds = stats::personalRecords(log);
    const std::set<Id> prs(prIds.begin(), prIds.end());
    for (const StrengthSet& s : log.sets) {
        if (s.deleted || s.type == "warmup" || s.date > today) continue;
        const Exercise* e = catalog.exercise(s.exerciseId);
        if (!e) continue;
        out.push_back({s.date, s.minute, e->skill, kBalance.xpSet, &s.sessionId});
        for (Skill h : helpedSkills(*e)) out.push_back({s.date, s.minute, h, kBalance.xpHelper, &s.sessionId});
        if (prs.count(s.id)) out.push_back({s.date, s.minute, e->skill, kBalance.xpPr, &s.sessionId});
    }
    for (const CardioEntry& c : log.cardio) {
        if (c.deleted || c.date > today) continue;
        const bool easy = (c.zone.empty() || c.zone == "zone2") && c.kind != "badminton" && c.kind != "sport";
        out.push_back({c.date, c.minute, Skill::Stamina,
                       c.minutes * (easy ? kBalance.xpZone2PerMin : kBalance.xpHardPerMin), &c.sessionId});
    }
    for (const MobilityEntry& m : log.mobility) {
        if (m.deleted || m.date > today) continue;
        out.push_back({m.date, m.minute, Skill::Mobility, m.minutes * kBalance.xpMobilityPerMin, nullptr});
    }
    for (const GoalTest& g : log.goalTests) {
        if (g.deleted || g.date > today) continue;
        out.push_back({g.date, 0, skillOfTest(g.testId), kBalance.xpGoalTest, nullptr});
    }
    std::stable_sort(out.begin(), out.end(), earlierEvent);
    return out;
}

std::vector<const GameModeChange*> modeChanges(const Log& log) {
    std::vector<const GameModeChange*> v;
    for (const GameModeChange& g : log.gameModes)
        if (!g.deleted) v.push_back(&g);
    std::stable_sort(v.begin(), v.end(), [](const GameModeChange* a, const GameModeChange* b) {
        if (a->date != b->date) return a->date < b->date;
        return a->updatedAt < b->updatedAt;
    });
    return v;
}

// Was the game on that day? The last change on or before the day decides.
bool gameOnAt(const std::vector<const GameModeChange*>& changes, Date day) {
    bool on = true;
    for (const GameModeChange* g : changes) {
        if (g->date > day) break;
        on = g->on;
    }
    return on;
}

struct Running {
    double xp = 0.0, peak = 0.0;
    int idle = 0;            // counted days since the last XP (frozen days don't count)
    bool trained = false;
    Date last;
};

// Walks the days from the first event to `today`, applying decay and XP.
// `onGain(event, appliedXp, levelBefore, levelAfter)` sees every gain.
template <typename F>
std::array<Running, kSkillCount> simulate(const Log& log, const Catalog& catalog, Date today, F onGain) {
    std::array<Running, kSkillCount> run{};
    const std::vector<Event> all = events(log, catalog, today);
    if (all.empty()) return run;
    const auto changes = modeChanges(log);
    std::size_t next = 0;
    for (Date day = all.front().date; day <= today; day = day.addDays(1)) {
        const bool frozen = pauseOn(log, day) != nullptr || !gameOnAt(changes, day);
        for (Running& r : run) {
            if (!r.trained || frozen) continue;
            ++r.idle;
            if (r.idle > kBalance.graceDays)
                r.xp = std::max(r.peak * kBalance.floorOfPeak, r.xp * (1.0 - kBalance.decayPerDay));
        }
        for (; next < all.size() && all[next].date == day; ++next) {
            const Event& e = all[next];
            Running& r = run[idx(e.skill)];
            const int before = levelForXp(r.xp);
            // Comeback: retraining is faster than first training.
            const bool comeback = r.xp + 1e-9 < r.peak;
            const double gain = e.xp * (comeback ? kBalance.comebackFactor : 1);
            r.xp += gain;
            r.peak = std::max(r.peak, r.xp);
            r.idle = 0;
            r.trained = true;
            r.last = day;
            onGain(e, static_cast<int>(std::lround(gain)), before, levelForXp(r.xp));
        }
    }
    return run;
}

} // namespace

const Balance& balance() { return kBalance; }

int pauseCap(const std::string& reason) {
    if (reason == "sick") return 14;
    if (reason == "injured") return 42;
    return 21;   // exams, travel
}

Date pauseEnd(const PausePeriod& p) {
    const Date capped = p.start.addDays(pauseCap(p.reason) - 1);
    return p.end < capped ? p.end : capped;
}

const PausePeriod* pauseOn(const Log& log, Date day) {
    for (const PausePeriod& p : log.pauses)
        if (!p.deleted && p.start <= day && day <= pauseEnd(p)) return &p;
    return nullptr;
}

bool frozenOn(const Log& log, Date day) {
    return pauseOn(log, day) != nullptr || !gameOnAt(modeChanges(log), day);
}

double costOfLevel(int level) {
    return std::round(kBalance.levelCost * std::pow(kBalance.levelGrowth, std::max(1, level) - 1));
}

double xpForLevel(int level) {
    double sum = 0.0;
    for (int l = 1; l < level; ++l) sum += costOfLevel(l);
    return sum;
}

int levelForXp(double xp) {
    int level = 1;
    double need = costOfLevel(1);        // XP to reach level + 1
    while (xp + 1e-9 >= need) { ++level; need += costOfLevel(level); }
    return level;
}

SkillSheet computeSheet(const Log& log, const Catalog& catalog, Date today) {
    const auto run = simulate(log, catalog, today, [](const Event&, int, int, int) {});
    const bool frozenToday = frozenOn(log, today);
    SkillSheet sheet;
    for (int i = 0; i < kSkillCount; ++i) {
        const Running& r = run[static_cast<std::size_t>(i)];
        SkillState& s = sheet.skills[static_cast<std::size_t>(i)];
        s.skill = static_cast<Skill>(i);
        s.xp = r.xp;
        s.peak = r.peak;
        s.level = levelForXp(r.xp);
        s.intoLevel = r.xp - xpForLevel(s.level);
        s.levelCost = xpForLevel(s.level + 1) - xpForLevel(s.level);
        s.comeback = r.xp + 1e-9 < r.peak;
        s.trained = r.trained;
        s.lastXp = r.last;
        const bool minutes = s.skill == Skill::Stamina || s.skill == Skill::Mobility;
        const double perUnit = (minutes ? kBalance.xpZone2PerMin : kBalance.xpSet)
                             * (s.comeback ? kBalance.comebackFactor : 1);
        s.toNext = std::max(1, static_cast<int>(std::ceil((s.levelCost - s.intoLevel) / perUnit - 1e-9)));
        if (r.trained && !frozenToday) {
            s.fading = r.idle > kBalance.graceDays && r.xp > r.peak * kBalance.floorOfPeak + 1e-9;
            const int until = kBalance.graceDays + 1 - r.idle;   // days until the first fading day
            if (until >= 1 && until <= kBalance.warnDays) s.fadesInDays = until;
        }
        sheet.totalLevel += s.level;
    }
    return sheet;
}

SessionGain sessionGain(const Log& log, const Catalog& catalog, const Id& sessionId, Date today) {
    SessionGain out;
    if (sessionId.empty()) return out;
    std::map<int, SkillGain> per;
    simulate(log, catalog, today, [&](const Event& e, int gain, int before, int after) {
        if (!e.sessionId || *e.sessionId != sessionId) return;
        const int key = static_cast<int>(e.skill);
        auto it = per.find(key);
        if (it == per.end()) it = per.insert({key, SkillGain{e.skill, 0, before, after}}).first;
        it->second.gained += gain;
        it->second.levelAfter = after;
        out.total += gain;
    });
    for (const auto& kv : per) out.skills.push_back(kv.second);
    std::stable_sort(out.skills.begin(), out.skills.end(),
                     [](const SkillGain& a, const SkillGain& b) { return a.gained > b.gained; });
    const std::vector<Id> prIds = stats::personalRecords(log);
    for (const StrengthSet& s : log.sets) {
        if (s.deleted || s.sessionId != sessionId) continue;
        if (std::find(prIds.begin(), prIds.end(), s.id) == prIds.end()) continue;
        if (std::find(out.prs.begin(), out.prs.end(), s.exerciseId) == out.prs.end()) out.prs.push_back(s.exerciseId);
    }
    return out;
}

int xpOnDays(const Log& log, const Catalog& catalog, Date from, Date to, Date today, int skill) {
    int total = 0;
    simulate(log, catalog, today, [&](const Event& e, int gain, int, int) {
        if (e.date < from || e.date > to) return;
        if (skill >= 0 && static_cast<int>(e.skill) != skill) return;
        total += gain;
    });
    return total;
}

int previewXp(const Catalog& catalog, const std::vector<std::pair<std::string, int>>& items) {
    int total = 0;
    for (const auto& item : items) {
        const Exercise* e = catalog.exercise(item.first);
        if (!e) continue;
        total += item.second * (kBalance.xpSet + kBalance.xpHelper * static_cast<int>(helpedSkills(*e).size()));
    }
    return total;
}

Quest weeklyQuest(const Program& p, const Log& log, Date anyDay) {
    const Date monday = anyDay.mondayOfWeek();
    Quest q;
    // A pause that touches the week changes its quest.
    const PausePeriod* pause = nullptr;
    for (int d = 0; d < 7 && !pause; ++d) pause = pauseOn(log, monday.addDays(d));
    if (!pause) {
        q.items = program::weekStatus(p, log, monday);
    } else {
        q.pauseReason = pause->reason;
        const int strength = program::doneInWeek(log, "strength", monday);
        const int cardio = program::doneInWeek(log, "cardio", monday);
        if (pause->reason == "exams") {
            for (int i = 0; i < p.examStrength; ++i) q.items.push_back({"Strength", "strength", i < strength});
            for (int i = 0; i < p.examCardio; ++i) q.items.push_back({"Zone 2 walk", "cardio", i < cardio});
        } else if (pause->reason == "travel") {
            q.items.push_back({"Any session", "any", strength + cardio > 0});
        } else {
            q.none = true;   // sick, injured: rest is the plan
        }
    }
    q.done = static_cast<int>(std::count_if(q.items.begin(), q.items.end(),
                                            [](const program::WeekItem& i) { return i.done; }));
    q.complete = !q.items.empty() && q.done == static_cast<int>(q.items.size());
    return q;
}

Streak streak(const Program& p, const Log& log, Date today) {
    Streak out;
    // Start at the week of the first session; earlier weeks don't exist yet.
    bool any = false;
    Date first = today;
    for (const Session& s : log.sessions) {
        if (s.deleted || s.date > today) continue;
        if (!any || s.date < first) first = s.date;
        any = true;
    }
    if (!any) return out;
    std::set<long> recorded;
    for (const RestTokenUse& t : log.tokenUses)
        if (!t.deleted) recorded.insert(t.week.mondayOfWeek().toDayNumber());

    const Date thisWeek = today.mondayOfWeek();
    for (Date week = first.mondayOfWeek(); week < thisWeek; week = week.addDays(7)) {
        const Quest q = weeklyQuest(p, log, week);
        if (q.complete) {
            ++out.weeks;
            out.tokens = std::min(kBalance.maxTokens, out.tokens + 1);
        } else if (!q.pauseReason.empty()) {
            ++out.weeks;                      // a paused week keeps the streak
        } else if (out.tokens > 0) {
            --out.tokens;                     // a rest token keeps a missed week
            ++out.weeks;
            if (!recorded.count(week.toDayNumber())) out.toSpend.push_back(week);
        } else {
            out.weeks = 0;
        }
    }
    const Quest now = weeklyQuest(p, log, today);
    if (now.complete) {
        ++out.weeks;
        out.tokens = std::min(kBalance.maxTokens, out.tokens + 1);
    }
    return out;
}

} // namespace ironlog::game

#include "core/Planner.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>

#include "core/Stats.h"

namespace ironlog::planner {

namespace {

bool contains(const std::vector<std::string>& v, const std::string& s) {
    return std::find(v.begin(), v.end(), s) != v.end();
}

bool isLegPattern(const std::string& p) { return p == "squat" || p == "hinge" || p == "lunge"; }
bool isStrengthPattern(const std::string& p) {
    return isLegPattern(p) || p == "push" || p == "pull" || p == "core";
}

bool needsDumbbells(const Exercise& e) {
    for (const auto& group : e.equipment)
        if (contains(group, "Dumbbells")) return true;
    return false;
}

std::string num(double v) {
    const double r = std::round(v * 10.0) / 10.0;
    std::string s = std::to_string(r);
    s.erase(s.find_last_not_of('0') + 1);
    if (!s.empty() && s.back() == '.') s.pop_back();
    return s;
}

std::string lowerFirst(std::string s) {
    if (!s.empty() && s[0] >= 'A' && s[0] <= 'Z') s[0] = static_cast<char>(s[0] - 'A' + 'a');
    return s;
}

int maxStress(const Exercise& e) { return *std::max_element(e.stress.begin(), e.stress.end()); }

// Cramming and "just one exercise" go by the "What's nearby?" chips, not a place.
bool usesNearby(const std::string& situation) { return situation == "cramming" || situation == "one"; }

// Exercises with a set logged today: a second plan on the same day doesn't repeat them.
std::set<std::string> doneOn(const Log& log, Date day) {
    std::set<std::string> out;
    for (const StrengthSet& s : log.sets)
        if (!s.deleted && s.date == day) out.insert(s.exerciseId);
    return out;
}

std::string joined(const std::vector<std::string>& names) {
    std::string out;
    for (std::size_t i = 0; i < names.size(); ++i) out += (i ? ", " : "") + names[i];
    return out;
}

bool trainedBefore(const Log& log, const std::string& id) {
    return std::any_of(log.sets.begin(), log.sets.end(),
                       [&](const StrengthSet& s) { return !s.deleted && s.exerciseId == id; });
}

// ADR-031: effectiveness, sport transfer, sustainability (joint stress),
// and a small bonus for staying with a known exercise (P10: fewer changes).
int score(const Exercise& e, const Profile& profile, const Log& log) {
    return e.effectiveness * 3 + e.sportTransfer * (profile.sport.empty() ? 1 : 2)
         + (e.compound ? 2 : 0) - maxStress(e) + (trainedBefore(log, e.id) ? 1 : 0);
}

// Everything but the body: equipment, quiet, small space.
bool fitsPlace(const Exercise& e, const Profile& profile, const Context& ctx, std::string* reason) {
    // Behind a "ready for…" gate that hasn't passed: treated like a place it
    // can't be done in, so no path plans it or offers it as a swap.
    if (std::find(ctx.locked.begin(), ctx.locked.end(), e.id) != ctx.locked.end()) {
        if (reason) *reason = "not unlocked yet";
        return false;
    }
    if (ctx.situation != "sport" && !hasEquipment(e, availableEquipment(profile, ctx))) {
        if (reason) *reason = "equipment not here";
        return false;
    }
    if (profile.quietOnly && !e.quiet) {
        if (reason) *reason = "quiet only";
        return false;
    }
    if (profile.smallSpace && e.impact) {
        if (reason) *reason = "small space";
        return false;
    }
    return true;
}

// The largest weight on hand that is <= want, else the lightest.
double snap(double want, const std::vector<double>& have) {
    if (have.empty()) return want;
    double best = have.front();
    for (double w : have)
        if (w <= want + 1e-9) best = w;
    return best;
}

// The next heavier weight on hand; -1 = already at the top.
double nextUp(double now, const std::vector<double>& have) {
    for (double w : have)
        if (w > now + 1e-9) return w;
    return -1.0;
}

struct LoadRules {
    bool mayIncrease = true;
    std::string noIncreaseReason;       // "cramming: no PR attempts"
};

// How many past days ended with every set at the top of the range at this weight.
int daysAtTop(const Log& log, const Exercise& e, double weight, Date today) {
    int days = 0;
    Date day;
    bool open = false, allTop = true;
    for (const StrengthSet& s : stats::setsOf(log, e.id)) {
        if (s.date > today || s.type == "warmup" || s.timed()) continue;
        if (open && s.date != day) { days += allTop ? 1 : 0; allTop = true; }
        day = s.date; open = true;
        if (s.reps < e.repsHigh || std::fabs(s.weight - weight) > 1e-9) allTop = false;
    }
    if (open && allTop) ++days;
    return days;
}

// P4 double progression + P10 one change at a time + P11 past the top weight.
void setLoad(PlanItem& item, const Exercise& e, const Log& log, const std::vector<double>& dumbbells,
             Date today, const LoadRules& rules) {
    const std::vector<StrengthSet> last = stats::lastSets(log, e.id, today.addDays(1));
    const bool db = needsDumbbells(e);

    if (e.kind == "hold") {
        item.seconds = e.seconds;
        if (last.empty() || !last.front().timed()) return;
        int lo = last.front().seconds, hi = lo;
        for (const StrengthSet& s : last) { lo = std::min(lo, s.seconds); hi = std::max(hi, s.seconds); }
        item.seconds = hi;
        // Short holds grow 5 s once every set reached the target; long blocks (walks) stay.
        if (e.seconds <= 60 && lo == hi && hi < 60) {
            if (rules.mayIncrease) {
                item.seconds = hi + 5;
                item.whyLines.push_back("+5 s: every hold reached " + std::to_string(hi) + " s last time.");
            } else {
                item.whyLines.push_back("Same hold as last time: " + rules.noIncreaseReason + ".");
            }
        }
        return;
    }

    if (last.empty() || last.front().timed()) {
        item.unit = Unit::Lb;
        item.weight = db ? snap(e.startWeightLb, dumbbells) : e.startWeightLb;
        item.reps = e.repsLow;
        item.whyLines.push_back(item.weight > 0 ? "First time: a light start. Add weight when every set reaches "
                                                      + std::to_string(e.repsHigh) + " reps."
                                                : "First time: start at the low end of the rep range.");
        return;
    }

    item.unit = last.back().unit;
    item.weight = last.back().weight;
    if (db && item.unit == Unit::Lb && item.weight > 0 && !dumbbells.empty()) item.weight = snap(item.weight, dumbbells);
    int lo = last.front().reps, hi = lo;
    for (const StrengthSet& s : last) { lo = std::min(lo, s.reps); hi = std::max(hi, s.reps); }
    const std::string unit = toString(item.unit);

    if (!rules.mayIncrease) {
        item.reps = std::clamp(lo, e.repsLow, e.repsHigh);
        item.whyLines.push_back("Same as last time, no increase: " + rules.noIncreaseReason + ".");
        return;
    }
    if (lo < e.repsHigh) {
        // Reps first: bring every set up, one rep at a time.
        item.reps = std::clamp(lo < hi ? hi : lo + 1, e.repsLow, e.repsHigh);
        item.whyLines.push_back((item.weight > 0 ? "Same weight" : "Bodyweight") + std::string(" until every set reaches ")
                                + std::to_string(e.repsHigh) + " reps (double progression).");
        return;
    }
    // Every set hit the top of the range → the next weight that exists.
    double next = -1.0;
    if (item.weight > 0) {
        if (db && item.unit == Unit::Lb) next = nextUp(item.weight, dumbbells);
        else if (!db) next = item.weight + (item.unit == Unit::Lb ? 10.0 : 5.0);
        else next = item.weight + 2.5;
    }
    if (next > 0) {
        item.whyLines.push_back("+" + num(next - item.weight) + " " + unit + ": every set reached "
                                + std::to_string(e.repsHigh) + " reps last time. Reps restart at " + std::to_string(e.repsLow) + ".");
        item.weight = next;
        item.reps = e.repsLow;
        return;
    }
    // P11: the heaviest weight (or bodyweight) at the top of the range.
    item.reps = e.repsHigh;
    const int days = daysAtTop(log, e, last.back().weight, today);
    if (days <= 1) item.cue = "Top of the range: lower for 3 s on every rep";
    else if (days == 2) item.cue = "3 s down, then pause 1 s at the bottom";
    else item.cue = "Ready for the one-leg or one-arm version: tap Swap, or keep the slow reps";
    item.whyLines.push_back(item.weight > 0 ? "You're at your heaviest weight and the top reps: make each rep harder instead."
                                            : "Top of the rep range: make each rep harder instead.");
}

PlanItem makeItem(const Exercise& e, const Profile& profile, const Context& ctx, const Log& log,
                  const body::State& state, Date today, LoadRules rules) {
    PlanItem item;
    item.exerciseId = e.id;
    item.name = e.name;
    item.kind = e.kind;
    item.pattern = e.pattern;
    item.sets = e.sets;
    item.compound = e.compound;
    item.why = e.why;
    item.restSeconds = e.pattern == "warmup" || e.pattern == "mobility" || e.pattern == "cardio" ? 0
                     : e.kind == "hold" ? 45 : e.compound ? 90 : 60;
    item.isNew = !trainedBefore(log, e.id)
              && std::any_of(log.sets.begin(), log.sets.end(), [](const StrengthSet& s) { return !s.deleted; })
              && isStrengthPattern(e.pattern);
    item.whyLines.push_back(e.why + ".");
    if (e.compound) item.whyLines.push_back("Compound lifts come first, while you're fresh.");

    // A joint on "hold" this week gets no increases (P7).
    for (int j = 0; j < kJointCount; ++j) {
        const Joint joint = static_cast<Joint>(j);
        if (rules.mayIncrease && state.at(joint).hold && e.stressOn(joint) > 0) {
            rules.mayIncrease = false;
            rules.noIncreaseReason = std::string("your ") + lowerFirst(toString(joint)) + " is on hold this week";
        }
    }
    setLoad(item, e, log, availableDumbbells(profile, ctx), today, rules);

    // Kneeling with a knee that needs care → pad it (ADR-026 swaps and cues).
    if (e.kneeling && (state.at(Joint::Knee).limited || state.at(Joint::Knee).hold)) {
        const std::string pad = "Pad your knee (folded mat), or skip the kneeling part";
        item.cue = item.cue.empty() ? pad : pad + ". " + item.cue;
    }
    for (int j = 0; j < kJointCount; ++j) {
        const Joint joint = static_cast<Joint>(j);
        const body::JointState& js = state.at(joint);
        if (js.limited && e.stressOn(joint) > 0)
            item.whyLines.push_back(std::string("Inside your limits: ") + lowerFirst(toString(joint)) + " stress "
                                    + std::to_string(e.stressOn(joint)) + " of 3, stage " + std::to_string(js.stage)
                                    + " allows up to " + std::to_string(body::maxStress(js.stage)) + ".");
    }
    return item;
}

// Candidates of one pattern that fit the place, best score first.
std::vector<const Exercise*> ranked(const std::string& pattern, bool compoundOnly, const Profile& profile,
                                    const Context& ctx, const Log& log, const Catalog& catalog) {
    std::vector<const Exercise*> out;
    for (const Exercise& e : catalog.exercises) {
        if (e.pattern != pattern || (compoundOnly && !e.compound)) continue;
        if (!fitsPlace(e, profile, ctx, nullptr)) continue;
        out.push_back(&e);
    }
    std::stable_sort(out.begin(), out.end(), [&](const Exercise* a, const Exercise* b) {
        return score(*a, profile, log) > score(*b, profile, log);
    });
    return out;
}

struct Picker {
    const Profile& profile;
    const Context& ctx;
    const Log& log;
    const Catalog& catalog;
    const body::State& state;
    std::set<std::string> used;
    std::vector<std::string> swaps;
    std::set<std::string> done;            // logged today already: not planned again
    std::vector<std::string> notRepeated;  // names the score liked but `done` turned down

    bool free(const Exercise* e) const { return e && !used.count(e->id) && !done.count(e->id); }

    // The best exercise for a pattern. The safety filter decides first; when
    // it turns down the one the score liked best, the swap is named.
    const Exercise* pick(const std::string& pattern, bool compoundOnly) {
        const std::vector<const Exercise*> all = ranked(pattern, compoundOnly, profile, ctx, log, catalog);
        const Exercise* ideal = nullptr;
        std::vector<std::string> passed;   // done today, and ranked above the pick
        for (const Exercise* e : all) {
            if (free(e)) { ideal = e; break; }
            if (!used.count(e->id) && done.count(e->id)) passed.push_back(e->name);
        }
        if (!ideal) return nullptr;
        for (const std::string& name : passed)
            if (!contains(notRepeated, name)) notRepeated.push_back(name);
        const body::Fit fit = body::fits(*ideal, state);
        if (fit.ok) { used.insert(ideal->id); return ideal; }

        // Closest allowed variant: the exercise's own alternatives, then the rest of the pattern.
        const Exercise* chosen = nullptr;
        for (const std::string& altId : ideal->alts) {
            const Exercise* alt = catalog.exercise(altId);
            if (free(alt) && (!compoundOnly || alt->compound) && allowed(*alt, profile, ctx, state)) { chosen = alt; break; }
        }
        if (!chosen)
            for (const Exercise* e : all)
                if (free(e) && body::fits(*e, state).ok) { chosen = e; break; }
        swaps.push_back(chosen ? ideal->name + " → " + chosen->name + " (for " + fit.reason() + ")"
                               : ideal->name + " left out (for " + fit.reason() + ")");
        if (chosen) used.insert(chosen->id);
        return chosen;
    }
};

Date rampStartOf(const Profile& profile, const Log& log, Date today) {
    Date start = profile.rampStart;   // year 1970 = none
    // A pause longer than 3 weeks starts a ramp the day after it ends.
    for (const PausePeriod& p : log.pauses) {
        if (p.deleted || p.end >= today) continue;
        if (p.end.toDayNumber() - p.start.toDayNumber() + 1 <= 21) continue;
        const Date after = p.end.addDays(1);
        if (start.year <= 1970 || after > start) start = after;
    }
    return start;
}

std::vector<std::string> cooldownPicks(const Log& log, const Catalog& catalog, Date today) {
    const Routine* addons = catalog.routine("addons");
    if (!addons) return {};
    const Date monday = today.mondayOfWeek();
    std::set<std::string> covered;
    auto cover = [&](const std::string& stretchId) {
        if (const Stretch* s = catalog.stretch(stretchId)) covered.insert(s->area);
    };
    for (const MobilityEntry& m : log.mobility) {
        if (m.deleted || m.date < monday || m.date > today) continue;
        if (const Routine* r = catalog.routine(m.routineId))
            for (const std::string& id : r->stretchIds) cover(id);
        for (const auto& kv : m.holds) cover(kv.first);
    }
    std::vector<std::string> out;
    for (const std::string& id : addons->stretchIds) {
        const Stretch* s = catalog.stretch(id);
        if (!s || covered.count(s->area)) continue;
        covered.insert(s->area);
        out.push_back(s->name);
        if (out.size() == 4) break;
    }
    return out;
}

std::string placeWord(const std::string& place) { return place.empty() ? "home" : place; }

double total(const std::vector<PlanItem>& items) {
    double sum = 0;
    for (const PlanItem& i : items) sum += itemMinutes(i);
    return sum;
}

// P2: make the main block fit. Isolation goes first, then sets, then the last exercise.
void fitBudget(std::vector<PlanItem>& items, int budget, std::size_t maxItems) {
    while (items.size() > maxItems) items.pop_back();
    while (total(items) > budget && items.size() > 1) {
        auto iso = std::find_if(items.rbegin(), items.rend(),
                                [](const PlanItem& i) { return !i.compound && i.pattern != "core"; });
        if (iso != items.rend()) { items.erase(std::next(iso).base()); continue; }
        auto fat = std::find_if(items.rbegin(), items.rend(), [](const PlanItem& i) { return i.sets > 2; });
        if (fat != items.rend()) { --fat->sets; continue; }
        items.pop_back();
    }
    while (total(items) > budget && !items.empty() && items.front().sets > 1) --items.front().sets;
}

// Compound first, then isolation, core last (stable inside each group).
void order(std::vector<PlanItem>& items) {
    auto rank = [](const PlanItem& i) { return i.pattern == "core" ? 2 : i.compound ? 0 : 1; };
    std::stable_sort(items.begin(), items.end(), [&](const PlanItem& a, const PlanItem& b) { return rank(a) < rank(b); });
}

void addAll(SessionPlan& plan, const std::vector<std::string>& ids, const Profile& profile, const Context& ctx,
            const Log& log, const Catalog& catalog, const body::State& state, Date today, std::vector<std::string>& swaps) {
    LoadRules still;
    still.mayIncrease = false;
    still.noIncreaseReason = "an easy day";
    for (const std::string& id : ids) {
        const Exercise* e = catalog.exercise(id);
        if (!e) continue;
        std::string reason;
        if (!allowed(*e, profile, ctx, state, &reason)) {
            if (!body::fits(*e, state).ok) swaps.push_back(e->name + " left out (for " + reason + ")");
            continue;
        }
        plan.items.push_back(makeItem(*e, profile, ctx, log, state, today, still));
    }
}

} // namespace

// ---- public pieces ---------------------------------------------------------

std::vector<std::string> availableEquipment(const Profile& profile, const Context& ctx) {
    std::vector<std::string> out;
    if (usesNearby(ctx.situation)) {
        for (const std::string& n : ctx.nearby) {
            if (n == "None") continue;
            out.push_back(n);
            if (n == "Chair") out.push_back("Box");   // a sturdy chair is a box to sit back to
        }
        return out;
    }
    const auto it = profile.equipment.find(placeWord(ctx.place));
    if (it == profile.equipment.end()) return out;
    if (!it->second.dumbbells.empty()) out.push_back("Dumbbells");
    out.insert(out.end(), it->second.other.begin(), it->second.other.end());
    return out;
}

std::vector<double> availableDumbbells(const Profile& profile, const Context& ctx) {
    if (usesNearby(ctx.situation) && !contains(ctx.nearby, "Dumbbells")) return {};
    const auto it = profile.equipment.find(placeWord(ctx.place));
    if (it == profile.equipment.end()) return {};
    std::vector<double> out = it->second.dumbbells;
    std::sort(out.begin(), out.end());
    return out;
}

bool hasEquipment(const Exercise& e, const std::vector<std::string>& available) {
    for (const auto& group : e.equipment) {
        const bool met = std::any_of(group.begin(), group.end(),
                                     [&](const std::string& item) { return contains(available, item); });
        if (!met) return false;
    }
    return true;
}

bool allowed(const Exercise& e, const Profile& profile, const Context& ctx, const body::State& state, std::string* reason) {
    if (!fitsPlace(e, profile, ctx, reason)) return false;
    const body::Fit fit = body::fits(e, state);
    if (!fit.ok && reason) *reason = fit.reason();
    return fit.ok;
}

double itemMinutes(const PlanItem& item) {
    if (item.kind == "hold") return item.sets * (item.seconds + item.restSeconds) / 60.0;
    return item.sets * (item.compound ? 3.0 : 2.0);
}

bool sportWithin24h(const Profile& profile, Date today) {
    if (profile.sport.empty()) return false;
    const int wd = today.weekday();
    return std::any_of(profile.sportDays.begin(), profile.sportDays.end(),
                       [&](int d) { return d == wd || d == (wd + 1) % 7; });
}

int rampWeek(const Profile& profile, const Log& log, Date today) {
    const Date start = rampStartOf(profile, log, today);
    if (start.year <= 1970 || start > today) return 0;
    const int week = static_cast<int>((today.toDayNumber() - start.toDayNumber()) / 7) + 1;
    return week <= 4 ? week : 0;   // 60, 70, 80, 90 %, then full
}

double rampFactor(const Profile& profile, const Log& log, Date today) {
    const int week = rampWeek(profile, log, today);
    return week == 0 ? 1.0 : 0.5 + 0.1 * week;
}

std::vector<std::string> swapOptions(const SessionPlan& plan, std::size_t index, const Profile& profile,
                                     const Context& ctx, const Catalog& catalog, const body::State& state) {
    std::vector<std::string> out;
    if (index >= plan.items.size()) return out;
    const PlanItem& item = plan.items[index];
    const Exercise* current = catalog.exercise(item.exerciseId);
    if (!current || !isStrengthPattern(current->pattern)) return out;
    const bool compoundOnly = plan.situation == "cramming";
    auto inPlan = [&](const std::string& id) {
        return std::any_of(plan.items.begin(), plan.items.end(), [&](const PlanItem& i) { return i.exerciseId == id; });
    };
    auto consider = [&](const Exercise* e) {
        if (!e || inPlan(e->id) || contains(out, e->id)) return;
        if (compoundOnly && !e->compound) return;
        if (allowed(*e, profile, ctx, state)) out.push_back(e->id);
    };
    for (const std::string& alt : current->alts) consider(catalog.exercise(alt));
    for (const Exercise& e : catalog.exercises)
        if (e.pattern == current->pattern) consider(&e);
    // "Just one exercise": the one move is the user's to choose, so any other
    // movement that passes the filter is offered too.
    if (plan.situation == "one")
        for (const Exercise& e : catalog.exercises)
            if (isStrengthPattern(e.pattern)) consider(&e);
    return out;
}

bool swap(SessionPlan& plan, std::size_t index, const std::string& exerciseId, const Profile& profile,
          const Context& ctx, const Log& log, const Catalog& catalog, const body::State& state, Date today) {
    const std::vector<std::string> options = swapOptions(plan, index, profile, ctx, catalog, state);
    const Exercise* e = catalog.exercise(exerciseId);
    if (!e || !contains(options, exerciseId)) return false;
    LoadRules rules;
    if (plan.situation == "cramming") { rules.mayIncrease = false; rules.noIncreaseReason = "cramming: no PR attempts"; }
    if (plan.situation == "one") { rules.mayIncrease = false; rules.noIncreaseReason = "a one-exercise day: no PR attempts"; }
    PlanItem fresh = makeItem(*e, profile, ctx, log, state, today, rules);
    fresh.sets = std::min(fresh.sets, std::max(1, plan.items[index].sets));
    plan.items[index] = fresh;
    return true;
}

// ---- the planner -----------------------------------------------------------

SessionPlan buildSession(const Profile& profile, const Context& ctx, const Log& log, const Catalog& catalog,
                         const Program& program, const body::State& state, Date today) {
    SessionPlan plan;
    plan.situation = ctx.situation;
    plan.place = placeWord(ctx.place);
    plan.limits = body::summary(log, today);
    std::vector<std::string> swaps;

    // ---- P5 "Before my sport": the RAMP warm-up only, no static holds (P8) ----
    if (ctx.situation == "sport") {
        const std::string sport = ctx.sportName.empty() ? "Sport" : ctx.sportName;
        plan.title = sport + " warm-up";
        plan.kind = "warmup";
        const std::vector<std::string> ids = ctx.sportWarmup.empty()
            ? std::vector<std::string>{"ramp1", "ramp2", "ramp3", "ramp4"} : ctx.sportWarmup;
        addAll(plan, ids, profile, ctx, log, catalog, state, today, swaps);
        plan.notes.push_back("Before " + lowerFirst(sport) + ": moving warm-up only (RAMP). No static holds — "
                             "they can lower power for a while. Stretch after play.");
        if (!swaps.empty()) {
            std::string note = "Swapped for safety: ";
            for (std::size_t i = 0; i < swaps.size(); ++i) note += (i ? " · " : "") + swaps[i];
            plan.notes.push_back(note);
        }
        plan.mainMinutes = static_cast<int>(std::lround(total(plan.items)));
        plan.minutes = plan.mainMinutes;
        return plan;
    }

    // ---- P5 "Just one exercise": a study break or a day with no drive ----
    // One move, 2 sets, a short warm-up. The movement trained longest ago
    // goes first, and never an exercise already done today.
    if (ctx.situation == "one") {
        plan.title = "One exercise";
        plan.kind = "single";   // not a planned strength session: no A/B slot, no quest tick
        plan.warmupMinutes = 2;
        plan.warmupText = "One easy round of the same move first: a few slow reps with no weight";

        std::vector<std::string> patterns = {"squat", "push", "pull", "hinge", "lunge", "core"};
        std::map<std::string, long long> lastDay;   // pattern → day number it was last trained
        for (const StrengthSet& s : log.sets) {
            if (s.deleted || s.date > today) continue;
            const Exercise* e = catalog.exercise(s.exerciseId);
            if (!e) continue;
            long long& day = lastDay[e->pattern];
            day = std::max<long long>(day, s.date.toDayNumber());
        }
        const bool sportSoon = sportWithin24h(profile, today);
        std::stable_sort(patterns.begin(), patterns.end(), [&](const std::string& a, const std::string& b) {
            const bool legA = sportSoon && isLegPattern(a), legB = sportSoon && isLegPattern(b);
            if (legA != legB) return legB;               // sport within a day: legs last
            return lastDay[a] < lastDay[b];              // never trained = 0 = first
        });

        LoadRules rules;
        rules.mayIncrease = false;
        rules.noIncreaseReason = "a one-exercise day: no PR attempts";
        Picker picker{profile, ctx, log, catalog, state, {}, {}, doneOn(log, today), {}};
        const Exercise* chosen = nullptr;
        for (int round = 0; round < 2 && !chosen; ++round) {
            for (const std::string& pattern : patterns)
                if ((chosen = picker.pick(pattern, false))) break;
            if (chosen || picker.done.empty()) break;
            // Everything that fits was done today: a repeat beats an empty plan.
            picker.done.clear();
            picker.notRepeated.clear();
            picker.swaps.clear();
            plan.notes.push_back("Everything that fits here was already done today, so this one is a repeat.");
        }
        if (chosen) {
            PlanItem item = makeItem(*chosen, profile, ctx, log, state, today, rules);
            item.sets = std::max(1, std::min(item.sets, 2));
            const auto it = lastDay.find(chosen->pattern);
            item.whyLines.push_back(it == lastDay.end() || it->second == 0
                ? "Picked because you haven't logged this movement yet."
                : "Picked because this is the movement you trained longest ago.");
            plan.items.push_back(item);
        }
        if (chosen) plan.notes.push_back("One exercise, 2 sets, no PR attempts. Tap Swap to pick a different one.");
        if (!picker.swaps.empty()) plan.notes.insert(plan.notes.begin(), "Swapped for safety: " + picker.swaps.front());
        plan.mainMinutes = static_cast<int>(std::lround(total(plan.items)));
        plan.minutes = plan.warmupMinutes + plan.mainMinutes;
        return plan;
    }

    // ---- P5 sore / tired: mobility + easy zone 2 + light core ----
    if (ctx.situation == "sore") {
        plan.title = "Recovery";
        plan.kind = "recovery";
        plan.warmupText = "Gentle walk on the spot, 2′";
        plan.warmupMinutes = 2;
        const bool allOver = ctx.sore.empty() || contains(ctx.sore, "All over");
        auto soreSkill = [&](const Exercise& e) {
            if (contains(ctx.sore, toString(e.skill))) return true;
            for (const std::string& m : e.mainMuscles)
                if (contains(ctx.sore, toString(skillOfMuscle(m)))) return true;
            return false;
        };
        std::vector<std::string> ids;
        for (const Exercise& e : catalog.exercises) {
            const bool mobility = e.pattern == "mobility";
            const bool lightCore = e.pattern == "core" && e.kind == "reps" && maxStress(e) <= 1;
            const bool easyCardio = e.pattern == "cardio";
            if (!mobility && !lightCore && !easyCardio) continue;
            if (lightCore && allOver) continue;
            // Gentle mobility and an easy walk help sore muscles; core work on a sore area does not.
            if (lightCore && soreSkill(e)) continue;
            ids.push_back(e.id);
        }
        addAll(plan, ids, profile, ctx, log, catalog, state, today, swaps);
        std::string parts;
        for (std::size_t i = 0; i < ctx.sore.size(); ++i) parts += (i ? ", " : "") + ctx.sore[i];
        plan.notes.push_back("Sore: " + (parts.empty() ? std::string("all over") : parts) + " — no heavy work today.");
        // The walk takes whatever time is left (5–20 min).
        const int budget = std::max(4, ctx.minutes - plan.warmupMinutes);
        for (PlanItem& item : plan.items) {
            if (item.pattern != "cardio") continue;
            double others = 0;
            for (const PlanItem& o : plan.items) if (&o != &item) others += itemMinutes(o);
            item.seconds = std::clamp(static_cast<int>(budget - others), 5, 20) * 60;
        }
        fitBudget(plan.items, budget, 6);
    } else {
        // ---- normal and cramming: strength ----
        const bool cramming = ctx.situation == "cramming";
        plan.kind = "strength";
        plan.slot = program::nextSlot(program, log, today);
        plan.title = cramming ? "Quick session" : "Strength " + plan.slot + " · " + plan.place;
        plan.warmupMinutes = cramming ? 4 : ctx.minutes <= 20 ? 5 : ctx.minutes <= 45 ? 6 : 8;
        plan.warmupText = cramming ? "Quick RAMP drills: march, arm circles, hip hinges, a few easy reps"
            : contains(availableEquipment(profile, ctx), "Treadmill") ? "Easy treadmill 3′ + RAMP drills"
                                                                       : "Brisk march 3′ + RAMP drills";
        plan.stretchMinutes = cramming ? 2 : ctx.minutes <= 30 ? 3 : ctx.minutes <= 60 ? 4 : 5;

        // P1: what this slot trains. Cramming = the three big compound patterns.
        std::vector<std::string> patterns;
        if (cramming) patterns = {"squat", "push", "pull"};
        else {
            const auto it = program.slotPatterns.find(plan.slot);
            patterns = it != program.slotPatterns.end() ? it->second
                                                         : std::vector<std::string>{"squat", "push", "pull", "core"};
        }

        // What may change today.
        LoadRules rules;
        const int week = rampWeek(profile, log, today);
        const bool sportSoon = sportWithin24h(profile, today);
        bool strengthYesterday = false;
        for (const Session& s : log.sessions)
            if (!s.deleted && s.kind == "strength" && s.date == today.addDays(-1)) strengthYesterday = true;
        if (cramming) { rules.mayIncrease = false; rules.noIncreaseReason = "cramming: no PR attempts"; }
        else if (week > 0) { rules.mayIncrease = false; rules.noIncreaseReason = "you're easing back in"; }

        // P3: filters, then score — one exercise per pattern.
        // An exercise already done today is not planned again: the next best
        // of the same movement takes its place, or the movement is left out.
        Picker picker{profile, ctx, log, catalog, state, {}, {}, doneOn(log, today), {}};
        bool repeats = false;
        for (int round = 0; round < 2; ++round) {
            for (const std::string& pattern : patterns) {
                const Exercise* e = picker.pick(pattern, cramming);
                if (!e) continue;
                LoadRules mine = rules;
                if (mine.mayIncrease && sportSoon && isLegPattern(e->pattern)) {
                    mine.mayIncrease = false;
                    mine.noIncreaseReason = "your sport is within a day";
                }
                plan.items.push_back(makeItem(*e, profile, ctx, log, state, today, mine));
            }
            if (!plan.items.empty() || picker.done.empty()) break;
            // Everything that fits was done today: a repeat beats an empty plan.
            picker.done.clear();
            picker.notRepeated.clear();
            picker.swaps.clear();
            repeats = true;
        }
        // Time left? Add accessories: isolation and extra patterns, best score first.
        const int budget = std::max(6, ctx.minutes - plan.warmupMinutes - plan.stretchMinutes);
        if (!cramming && ctx.minutes >= 45) {
            std::vector<const Exercise*> extras;
            for (const Exercise& e : catalog.exercises)
                if (isStrengthPattern(e.pattern) && picker.free(&e) && allowed(e, profile, ctx, state)
                    && !(sportSoon && isLegPattern(e.pattern)))
                    extras.push_back(&e);
            std::stable_sort(extras.begin(), extras.end(), [&](const Exercise* a, const Exercise* b) {
                if (a->compound != b->compound) return !a->compound;   // isolation is what's missing
                return score(*a, profile, log) > score(*b, profile, log);
            });
            for (const Exercise* e : extras) {
                if (plan.items.size() >= 7) break;
                PlanItem item = makeItem(*e, profile, ctx, log, state, today, rules);
                if (total(plan.items) + itemMinutes(item) > budget) continue;
                item.whyLines.push_back("Added because today has time for it; it's the first to go on a short day.");
                plan.items.push_back(item);
                picker.used.insert(e->id);
            }
        }
        swaps = picker.swaps;
        order(plan.items);

        // Fewer sets when the day calls for it — sets only, loads stay (P10).
        if (ctx.minutes <= 20)
            for (PlanItem& i : plan.items) i.sets = std::max(1, std::min(i.sets, 2));
        if (sportSoon) {
            bool any = false;
            for (PlanItem& i : plan.items)
                if (isLegPattern(i.pattern)) { i.sets = std::min(i.sets, 2); any = true; }
            if (any) plan.notes.push_back("Sport within a day: legs stay light — 2 sets, no increases.");
        }
        if (strengthYesterday && !cramming) {
            for (PlanItem& i : plan.items) i.sets = std::min(i.sets, 2);
            plan.notes.push_back("You did strength yesterday: 2 sets each today. Muscles like about 48 h between hard sessions.");
        }
        if (week > 0 && !cramming) {
            const double f = rampFactor(profile, log, today);
            for (PlanItem& i : plan.items) i.sets = std::max(1, static_cast<int>(std::lround(i.sets * f)));
            plan.notes.push_back("Lighter start, week " + std::to_string(week) + ": about "
                                 + std::to_string(static_cast<int>(std::lround(f * 100)))
                                 + " % of your normal sets, then +10 % a week until full.");
        }
        if (repeats)
            plan.notes.push_back("Everything that fits here was already done today, so this plan repeats it.");
        else if (!picker.notRepeated.empty())
            plan.notes.push_back("Already done today, so not planned again: " + joined(picker.notRepeated) + ".");
        if (cramming) plan.notes.push_back("Cramming: compound only, no PR attempts. Counts toward the exam-week minimum.");
        fitBudget(plan.items, budget, ctx.minutes <= 20 ? 3 : 7);
        plan.cooldown = cooldownPicks(log, catalog, today);
    }

    if (!swaps.empty()) {
        std::string note = "Swapped for safety: ";
        for (std::size_t i = 0; i < swaps.size(); ++i) note += (i ? " · " : "") + swaps[i];
        plan.notes.insert(plan.notes.begin(), note);
    }
    plan.mainMinutes = static_cast<int>(std::lround(total(plan.items)));
    plan.minutes = plan.warmupMinutes + plan.mainMinutes + plan.stretchMinutes;
    return plan;
}

} // namespace ironlog::planner

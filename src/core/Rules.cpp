#include "core/Rules.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <sstream>

#include "core/Body.h"
#include "core/Cardio.h"
#include "core/Stats.h"

namespace ironlog::rules {

namespace {

// Lower case, letters and digits only: "Lower back" == "lowerback" == "lower-back".
std::string plain(const std::string& s) {
    std::string out;
    for (char ch : s)
        if (std::isalnum(static_cast<unsigned char>(ch)))
            out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(ch))));
    return out;
}

std::optional<Joint> jointOf(const std::string& arg) {
    const std::string want = plain(arg);
    for (int j = 0; j < kJointCount; ++j)
        if (plain(toString(static_cast<Joint>(j))) == want) return static_cast<Joint>(j);
    return std::nullopt;
}

bool inWindow(Date d, Date asOf) { return d <= asOf && d > asOf.addDays(-7); }

bool isWalk(const CardioEntry& c) { return !c.deleted && (c.kind == "treadmill" || c.kind == "walk"); }

double numberOf(const std::string& s) {
    char* end = nullptr;
    const double v = std::strtod(s.c_str(), &end);
    return end == s.c_str() ? 0.0 : v;
}

bool compare(double a, const std::string& op, double b) {
    const bool same = std::fabs(a - b) < 1e-9;
    if (op == "==") return same;
    if (op == "!=") return !same;
    if (op == "<") return a < b && !same;
    if (op == "<=") return a < b || same;
    if (op == ">") return a > b && !same;
    if (op == ">=") return a > b || same;
    return false;
}

bool has(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }

bool allHold(const std::vector<Condition>& when, const Log& log, const Profile& profile, const Catalog& catalog,
             Date today, const std::vector<std::string>* gates) {
    return std::all_of(when.begin(), when.end(),
                       [&](const Condition& c) { return holds(c, log, profile, catalog, today, gates); });
}

// The newest answer the user gave to one offer.
const TriggerResponse* lastResponse(const Log& log, const std::string& id) {
    const TriggerResponse* best = nullptr;
    for (const TriggerResponse& r : log.triggers) {
        if (r.deleted || r.triggerId != id) continue;
        if (!best || best->date < r.date || (best->date == r.date && best->updatedAt <= r.updatedAt)) best = &r;
    }
    return best;
}

std::optional<Date> firstSession(const Log& log) {
    std::optional<Date> first;
    for (const Session& s : log.sessions)
        if (!s.deleted && (!first || s.date < *first)) first = s.date;
    return first;
}

std::string joinNames(const std::vector<std::string>& names) {
    std::string out;
    for (std::size_t i = 0; i < names.size(); ++i) {
        if (i > 0) out += i + 1 == names.size() ? " and " : ", ";
        out += names[i];
    }
    if (!out.empty()) out[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(out[0])));
    return out;
}

} // namespace

// ---- the condition language ------------------------------------------------

const std::vector<std::string>& knownStats() {
    static const std::vector<std::string> names = {
        "cardio.week",      // week of the cardio program (0 = no talk test yet)
        "walks.week",       // walks saved in the window
        "walk.minutes",     // the longest walk in the window
        "sessions.week",    // sessions in the window; :kind narrows it (prehab, strength…)
        "sets.week",        // sets of :exercise in the window
        "pain.max",         // highest pain reported in the window; :joint narrows it
        "limited",          // 1 when :joint (or any joint) has a limitation
        "stage",            // the stage of :joint (4 = no limitation)
        "impact.blocked",   // 1 when a limitation or red flag keeps impact out
        "e1rm.falling",     // sessions in a row a compound lift's estimated max fell
        "program.weeks",    // weeks since the first strength set
        "best.reps",        // most reps of :exercise in one loaded set, last 4 weeks
        "goal",             // the newest result of test record :id (0 = none)
        "kv",               // a profile value by :key, as a number (0 = not set)
        "gate",             // 1 when gate :id is passed (triggers only)
        "sport",            // 1 when the profile names a sport
    };
    return names;
}

bool knownStat(const std::string& name) { return has(knownStats(), name); }

std::optional<Condition> parseCondition(const std::string& text, std::string* error) {
    const auto fail = [&](const std::string& why) -> std::optional<Condition> {
        if (error) *error = "\"" + text + "\": " + why;
        return std::nullopt;
    };
    std::vector<std::string> words;
    std::istringstream in(text);
    for (std::string w; in >> w;) words.push_back(w);
    if (words.size() != 3 && words.size() != 6) return fail("expected <stat> <op> <number> [for <N> weeks]");

    Condition c;
    c.text = text;
    const std::size_t colon = words[0].find(':');
    c.stat = words[0].substr(0, colon);
    if (colon != std::string::npos) c.arg = words[0].substr(colon + 1);
    if (!knownStat(c.stat)) return fail("unknown stat \"" + c.stat + "\"");

    static const std::vector<std::string> ops = {"<", "<=", "==", "!=", ">=", ">"};
    c.op = words[1];
    if (!has(ops, c.op)) return fail("unknown comparison \"" + c.op + "\"");

    char* end = nullptr;
    c.value = std::strtod(words[2].c_str(), &end);
    if (end == words[2].c_str() || *end != '\0') return fail("\"" + words[2] + "\" is not a number");

    if (words.size() == 6) {
        if (words[3] != "for" || (words[5] != "weeks" && words[5] != "week")) return fail("expected \"for <N> weeks\"");
        c.weeks = std::atoi(words[4].c_str());
        if (c.weeks < 1 || c.weeks > 104) return fail("weeks must be 1 to 104");
    }
    return c;
}

// ---- derived stats ----------------------------------------------------------

double stat(const Log& log, const Profile& profile, const Catalog& catalog, const std::string& name,
            const std::string& arg, Date asOf, const std::vector<std::string>* passedGates) {
    if (name == "cardio.week") return cardio::weekOf(cardio::baseOf(profile), asOf);

    if (name == "walks.week" || name == "walk.minutes") {
        int count = 0, longest = 0;
        for (const CardioEntry& c : log.cardio) {
            if (!isWalk(c) || !inWindow(c.date, asOf)) continue;
            ++count;
            longest = std::max(longest, c.minutes);
        }
        return name == "walks.week" ? count : longest;
    }

    if (name == "sessions.week") {
        int n = 0;
        for (const Session& s : log.sessions)
            if (!s.deleted && inWindow(s.date, asOf) && (arg.empty() || s.kind == arg)) ++n;
        return n;
    }

    if (name == "sets.week") {
        int n = 0;
        for (const StrengthSet& s : log.sets)
            if (!s.deleted && s.exerciseId == arg && inWindow(s.date, asOf)) ++n;
        return n;
    }

    if (name == "pain.max") {
        const auto joint = jointOf(arg);
        if (!arg.empty() && !joint) return 0.0;
        int worst = 0;
        for (const PainReport& p : log.pain) {
            if (p.deleted || p.kind == PainKind::RedFlagCleared || !inWindow(p.date, asOf)) continue;
            if (joint && p.joint != *joint) continue;
            worst = std::max(worst, p.level);
        }
        return worst;
    }

    if (name == "limited" || name == "stage" || name == "impact.blocked") {
        const body::State state = body::currentState(log, asOf);
        if (name == "impact.blocked") return cardio::impactBlocked(state) ? 1.0 : 0.0;
        const auto joint = jointOf(arg);
        if (name == "limited") {
            if (arg.empty()) return state.anyLimited() ? 1.0 : 0.0;
            return joint && (state.at(*joint).limited || state.at(*joint).redFlag) ? 1.0 : 0.0;
        }
        if (!joint) return body::kMaxStage;
        return state.at(*joint).limited ? state.at(*joint).stage : body::kMaxStage;
    }

    if (name == "e1rm.falling") {
        std::vector<std::string> seen;
        int worst = 0;
        for (const StrengthSet& s : log.sets) {
            if (s.deleted || s.timed() || has(seen, s.exerciseId)) continue;
            seen.push_back(s.exerciseId);
            const Exercise* e = catalog.exercise(s.exerciseId);
            if (!e || !e->compound) continue;
            std::vector<stats::ProgressPoint> h = stats::e1rmHistory(log, s.exerciseId);
            h.erase(std::remove_if(h.begin(), h.end(), [&](const stats::ProgressPoint& p) { return p.date > asOf; }), h.end());
            int falls = 0;
            for (std::size_t i = h.size(); i-- > 1 && h[i].value < h[i - 1].value - 1e-9;) ++falls;
            worst = std::max(worst, falls);
        }
        return worst;
    }

    if (name == "program.weeks") {
        std::optional<Date> first;
        for (const StrengthSet& s : log.sets)
            if (!s.deleted && (!first || s.date < *first)) first = s.date;
        if (!first || *first > asOf) return 0.0;
        return static_cast<double>((asOf.toDayNumber() - first->toDayNumber()) / 7);
    }

    if (name == "best.reps") {
        int best = 0;
        for (const StrengthSet& s : log.sets) {
            if (s.deleted || s.exerciseId != arg || s.weight <= 0.0) continue;
            if (s.date > asOf || s.date <= asOf.addDays(-28)) continue;
            best = std::max(best, s.reps);
        }
        return best;
    }

    if (name == "goal") {
        const auto t = lastTest(log, arg, asOf.addDays(1));
        return t ? t->value : 0.0;
    }

    if (name == "kv") {
        const auto it = profile.kv.find(arg);
        return it == profile.kv.end() ? 0.0 : numberOf(it->second);
    }

    if (name == "gate") return passedGates && has(*passedGates, arg) ? 1.0 : 0.0;

    if (name == "sport") return !profile.sport.empty() && plain(profile.sport) != "none" ? 1.0 : 0.0;

    return 0.0;
}

bool holds(const Condition& c, const Log& log, const Profile& profile, const Catalog& catalog, Date today,
           const std::vector<std::string>* passedGates) {
    const int windows = std::max(1, c.weeks);
    for (int w = 0; w < windows; ++w) {
        const double v = stat(log, profile, catalog, c.stat, c.arg, today.addDays(-7L * w), passedGates);
        if (!compare(v, c.op, c.value)) return false;
    }
    return true;
}

// ---- goal tests -------------------------------------------------------------

std::vector<std::string> GoalTestDef::recordIds() const {
    if (sides.empty()) return {id};
    std::vector<std::string> out;
    for (const TestSide& s : sides) out.push_back(id + "-" + s.key);
    return out;
}

std::optional<GoalTest> lastTest(const Log& log, const std::string& recordId, std::optional<Date> before) {
    std::optional<GoalTest> best;
    for (const GoalTest& g : log.goalTests) {
        if (g.deleted || g.testId != recordId) continue;
        if (before && !(g.date < *before)) continue;
        if (!best || best->date < g.date || (best->date == g.date && best->updatedAt <= g.updatedAt)) best = g;
    }
    return best;
}

std::optional<Date> nextDue(const Log& log, const RuleSet& rules, const GoalTestDef& test) {
    std::optional<Date> newest;
    for (const std::string& id : test.recordIds())
        if (const auto t = lastTest(log, id); t && (!newest || *newest < t->date)) newest = t->date;
    if (!newest) return std::nullopt;
    return newest->addDays(rules.testEveryDays);
}

std::string deltaText(double now, double before, bool lowerIsBetter) {
    const double d = now - before;
    if (std::fabs(d) < 1e-9) return "same";
    const bool better = lowerIsBetter ? d < 0 : d > 0;
    char number[32];
    const double mag = std::fabs(d);
    if (std::fabs(mag - std::round(mag)) < 1e-9) std::snprintf(number, sizeof number, "%.0f", mag);
    else std::snprintf(number, sizeof number, "%.1f", mag);
    // U+2212 minus, U+2191 / U+2193 arrows.
    return std::string(d > 0 ? "+" : "\xE2\x88\x92") + number
         + (better ? " \xE2\x86\x91 better" : " \xE2\x86\x93 worse");
}

// ---- the rule set -----------------------------------------------------------

const Gate* RuleSet::gate(const std::string& id) const {
    for (const Gate& g : gates) if (g.id == id) return &g;
    return nullptr;
}
const Trigger* RuleSet::trigger(const std::string& id) const {
    for (const Trigger& t : triggers) if (t.id == id) return &t;
    return nullptr;
}
const GoalTestDef* RuleSet::test(const std::string& id) const {
    for (const GoalTestDef& t : tests) if (t.id == id) return &t;
    return nullptr;
}

std::string resolveValue(const std::string& value, Date today) {
    if (value.rfind("today", 0) != 0) return value;
    const std::string rest = value.substr(5);
    if (rest.empty()) return today.toIso();
    if (rest[0] != '+' && rest[0] != '-') return value;
    char* end = nullptr;
    const long days = std::strtol(rest.c_str(), &end, 10);
    return *end == '\0' ? today.addDays(days).toIso() : value;
}

bool Result::passed(const std::string& gateId) const { return has(passedGates, gateId); }

Result evaluate(const Log& log, const Profile& profile, const Catalog& catalog, const RuleSet& rules, Date today) {
    Result r;

    // 1. Gates. A gate can't lean on another gate: no order to get wrong.
    for (const Gate& g : rules.gates)
        if (allHold(g.when, log, profile, catalog, today, nullptr)) r.passedGates.push_back(g.id);

    // 2. Triggers → offers, unless the user answered lately.
    for (const Trigger& t : rules.triggers) {
        if (const TriggerResponse* last = lastResponse(log, t.id)) {
            const long age = today.toDayNumber() - last->date.toDayNumber();
            if (!last->accepted && age < rules.notNowDays) continue;
            if (last->accepted && (t.repeatDays <= 0 || age < t.repeatDays)) continue;
        }
        if (!allHold(t.when, log, profile, catalog, today, &r.passedGates)) continue;
        Offer o;
        o.id = t.id; o.over = t.over; o.title = t.title; o.text = t.text; o.accept = t.accept;
        o.snack = t.snack; o.why = t.why; o.source = t.source; o.effects = t.effects;
        r.offers.push_back(std::move(o));
    }

    // 3. Goal tests: due every testEveryDays; the first time after a week of use.
    const auto first = firstSession(log);
    std::vector<std::string> names;
    int minutes = 0;
    for (const GoalTestDef& t : rules.tests) {
        if (!allHold(t.when, log, profile, catalog, today, &r.passedGates)) continue;
        const auto due = nextDue(log, rules, t);
        const bool isDue = due ? *due <= today : (first && first->addDays(7) <= today);
        if (!isDue) continue;
        r.testsDue.push_back(t.id);
        names.push_back(t.shortName.empty() ? t.name : t.shortName);
        minutes += t.minutes;
    }
    if (!r.testsDue.empty()) {
        const TriggerResponse* last = lastResponse(log, kTestsOfferId);
        if (!last || today.toDayNumber() - last->date.toDayNumber() >= rules.notNowDays) {
            Offer o;
            o.id = kTestsOfferId;
            o.tests = true;
            o.over = "Goal tests are due";
            const std::size_t n = r.testsDue.size();
            o.title = std::to_string(n) + (n == 1 ? " test" : " tests") + " \xC2\xB7 about " + std::to_string(minutes) + " min";
            o.text = joinNames(names) + ". They show what's getting better.";
            o.accept = "Start";
            o.why = rules.testsWhy;
            o.source = "Your plan: re-test every " + std::to_string(rules.testEveryDays / 7) + " weeks";
            r.offers.push_back(std::move(o));
        }
    }
    return r;
}

} // namespace ironlog::rules

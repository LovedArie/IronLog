#pragma once
// Rules.h — ONE engine for gates, goal tests and "ready for…" triggers
// (arc42 §8.19, ADR-027, F26).
//
//   gate     criteria + a minimum time → unlocks an exercise, a stage or a phase
//   trigger  a condition → an OFFER on Today. The user says yes or "Not now".
//            Nothing ever changes by itself.
//   test     a measurement that is due every 4 weeks
//
// The rules are data (data/rules/*.json). Conditions use a small CLOSED
// language — no scripting:
//
//     <stat>[:<argument>] <op> <number> [for <N> weeks]
//     walks.week >= 1 for 4 weeks        pain.max:knee <= 3 for 3 weeks
//
// A rule's conditions are joined by "and". "for N weeks" means: true in
// each of the last N seven-day windows (ending today, 7 days ago, …).
//
// evaluate() is a pure function of (log, profile, catalog, rules, today).

#include <optional>
#include <string>
#include <vector>

#include "core/Catalog.h"
#include "core/Records.h"

namespace ironlog::rules {

struct Condition {
    std::string stat;          // "pain.max"
    std::string arg;           // "knee" ("" = none)
    std::string op;            // <  <=  ==  !=  >=  >
    double value = 0.0;
    int weeks = 0;             // 0 = now only
    std::string text;          // as written in the file
};
// nullopt (and a reason in *error) when the text isn't in the language.
std::optional<Condition> parseCondition(const std::string& text, std::string* error = nullptr);
// The stats the language knows. Anything else is a mistake in the rule file.
const std::vector<std::string>& knownStats();
bool knownStat(const std::string& name);

struct Gate {
    std::string id;            // "reverse-lunge"
    std::string title;         // "Reverse lunge"
    std::string text;          // "3 pain-free weeks of step-ups"
    std::string kind;          // exercise | stage | phase | program
    std::string target;        // exercise id, "knee:2", "phase-2"…
    std::vector<Condition> when;
};

// What saying yes changes: one Profile::kv entry. value "today" or "today+7"
// becomes an ISO date when the offer is accepted.
struct Effect {
    std::string key;
    std::string value;
};
std::string resolveValue(const std::string& value, Date today);

struct Trigger {
    std::string id;            // "intervals"
    std::string over;          // "Ready for…"
    std::string title;         // "Intervals, once a week"
    std::string text;          // the reason, with the question
    std::string accept;        // "Add it"
    std::string snack;         // shown after yes
    std::vector<std::string> why;
    std::string source;
    std::vector<Condition> when;
    std::vector<Effect> effects;
    int repeatDays = 0;        // 0 = never again after a yes
};

struct TestSide {
    std::string key;           // "right" → records are "<test id>-right"
    std::string label;         // "Right leg"
};
struct GoalTestDef {
    std::string id;            // balance | reach | gassed
    std::string name;          // "Single-leg balance"
    std::string shortName;     // "balance"
    std::string skill;         // Legs | Mobility | Stamina
    std::string input;         // timer | stepper | choice
    std::string how;
    std::string safety;
    std::string unit;          // s | cm | min
    bool lowerIsBetter = false;
    std::vector<TestSide> sides;       // empty = one value, record id = test id
    std::vector<int> choices;          // input "choice"
    int maxSeconds = 60;               // input "timer": stops by itself
    int minutes = 3;                   // about how long it takes
    std::string later;                 // "Ask me after my next game" ("" = "Skip this test")
    double passAtLeast = 0.0;          // every side ≥ this → passText (0 = none)
    std::string passText;
    std::vector<Condition> when;       // the test only exists when these hold
    // The GoalTest::testId values this test writes.
    std::vector<std::string> recordIds() const;
};

struct RuleSet {
    std::vector<Gate> gates;
    std::vector<Trigger> triggers;     // in priority order: the first that fires is shown
    std::vector<GoalTestDef> tests;
    int testEveryDays = 28;
    int notNowDays = 7;                // "Not now" hides an offer this long (Q14)
    std::vector<std::string> testsWhy;
    const Gate* gate(const std::string& id) const;
    const Trigger* trigger(const std::string& id) const;
    const GoalTestDef* test(const std::string& id) const;
};

constexpr const char* kTestsOfferId = "goal-tests";

struct Offer {
    std::string id;            // the trigger id, or kTestsOfferId
    bool tests = false;        // the "Goal tests are due" card
    std::string over, title, text, accept, snack;
    std::vector<std::string> why;
    std::string source;
    std::vector<Effect> effects;
};

struct Result {
    std::vector<std::string> passedGates;
    std::vector<Offer> offers;         // every offer that may show; Today shows the first
    std::vector<std::string> testsDue; // goal-test ids
    bool passed(const std::string& gateId) const;
};

Result evaluate(const Log& log, const Profile& profile, const Catalog& catalog, const RuleSet& rules, Date today);

// One derived stat on one day (the 7-day window ends on `asOf`). Unknown → 0.
// `passedGates` feeds "gate:<id>"; nullptr = no gate counts as passed.
double stat(const Log& log, const Profile& profile, const Catalog& catalog, const std::string& name,
            const std::string& arg, Date asOf, const std::vector<std::string>* passedGates = nullptr);
bool holds(const Condition& c, const Log& log, const Profile& profile, const Catalog& catalog, Date today,
           const std::vector<std::string>* passedGates = nullptr);

// The newest result of one test record ("balance-right"), if any.
std::optional<GoalTest> lastTest(const Log& log, const std::string& recordId, std::optional<Date> before = std::nullopt);
// The day a test is next due (nullopt = never done).
std::optional<Date> nextDue(const Log& log, const RuleSet& rules, const GoalTestDef& test);

// "+4 ↑ better" · "−1 ↓ worse" · "same": arrow + sign + word, never colour alone.
std::string deltaText(double now, double before, bool lowerIsBetter);

} // namespace ironlog::rules

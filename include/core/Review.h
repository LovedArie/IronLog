#pragma once
// Review.h — "How was it?" pre-picked answers (arc42 §8.15, F10).
// The app guesses Overall and Energy from the session; the user confirms
// with one tap or picks another chip. Joints is ALWAYS "fine": pain is
// never pre-picked — the user must tap it. Pure functions.

#include <string>
#include <vector>

#include "core/Records.h"

namespace ironlog::review {

struct Inputs {
    int plannedSets = 0;       // sets the plan asked for
    int doneSets = 0;          // sets logged
    int onTargetSets = 0;      // logged sets that reached the target reps / seconds
    int prs = 0;               // personal records in this session
    bool cramming = false;     // Train now situation
    bool examsPause = false;   // an exams pause is running today
    std::string lastEnergy;    // the previous review's energy; "" = none yet
};

struct Suggestion {
    SessionReview review;      // overall, energy, joints, prefilled filled in
    std::string whyOverall;    // shown under the chips: "suggested: …"
    std::string whyEnergy;
};

Suggestion suggest(const Inputs& in);

// Which answers the user kept as suggested (stored as SessionReview::prefilled,
// so later analysis can tell "confirmed" from "chosen").
std::vector<std::string> keptSuggestions(const Suggestion& s, const std::string& overall,
                                         const std::string& energy, const std::string& joints);

// Inputs that come from the log.
std::string lastEnergy(const Log& log);
bool examsPauseOn(const Log& log, Date today);

} // namespace ironlog::review

#include "core/Review.h"

namespace ironlog::review {

Suggestion suggest(const Inputs& in) {
    Suggestion s;
    const std::string of = std::to_string(in.onTargetSets) + " of " + std::to_string(in.plannedSets);

    // Overall: a PR → great; ≥ 90 % of planned sets on target → good;
    // < 60 % → rough; else ok.
    const double share = in.plannedSets > 0 ? static_cast<double>(in.onTargetSets) / in.plannedSets : 0.0;
    if (in.prs > 0) {
        s.review.overall = "great";
        s.whyOverall = in.prs == 1 ? "a personal record today" : std::to_string(in.prs) + " personal records today";
    } else if (in.plannedSets > 0 && share >= 0.9) {
        s.review.overall = "good";
        s.whyOverall = of + " planned sets on target";
    } else if (in.plannedSets > 0 && share < 0.6) {
        s.review.overall = "rough";
        s.whyOverall = of + " planned sets on target. Short days happen";
    } else {
        s.review.overall = "ok";
        s.whyOverall = in.plannedSets > 0 ? of + " planned sets on target" : "nothing was planned to compare with";
    }

    // Energy: exams or cramming → low; otherwise the same as last time.
    if (in.examsPause || in.cramming) {
        s.review.energy = "low";
        s.whyEnergy = in.examsPause ? "you're in an exams pause" : "a cramming day";
    } else if (!in.lastEnergy.empty()) {
        s.review.energy = in.lastEnergy;
        s.whyEnergy = "same as last time";
    } else {
        s.review.energy = "normal";
        s.whyEnergy = "the usual";
    }

    s.review.joints = "fine";   // never pre-pick pain
    s.review.prefilled = {"overall", "energy", "joints"};
    return s;
}

std::vector<std::string> keptSuggestions(const Suggestion& s, const std::string& overall,
                                         const std::string& energy, const std::string& joints) {
    std::vector<std::string> kept;
    if (overall == s.review.overall) kept.push_back("overall");
    if (energy == s.review.energy) kept.push_back("energy");
    if (joints == s.review.joints) kept.push_back("joints");
    return kept;
}

std::string lastEnergy(const Log& log) {
    const SessionReview* last = nullptr;
    for (const SessionReview& r : log.reviews) {
        if (r.deleted || r.energy.empty()) continue;
        if (!last || r.date > last->date || (r.date == last->date && r.updatedAt >= last->updatedAt)) last = &r;
    }
    return last ? last->energy : "";
}

bool examsPauseOn(const Log& log, Date today) {
    for (const PausePeriod& p : log.pauses)
        if (!p.deleted && p.reason == "exams" && p.start <= today && today <= p.end) return true;
    return false;
}

} // namespace ironlog::review

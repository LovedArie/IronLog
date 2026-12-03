#pragma once
// Stats.h — analysis of the log as free functions (ADR-004), v2.
// Rules from arc42 §8.13: Epley e1RM, strict PRs, Monday–Sunday weeks,
// weekly sets per muscle (main = 1 set, helper = ½ — the half-set rule).
// "today" is always a parameter; nothing here reads the clock.

#include <array>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "core/Catalog.h"
#include "core/Records.h"

namespace ironlog::stats {

// Estimated one-rep max in the same unit as `weight`. 1 rep → the weight.
double epleyOneRepMax(double weight, int reps);

// Live sets of one exercise, oldest first.
std::vector<StrengthSet> setsOf(const Log& log, const std::string& exerciseId);
// The sets of the last day the exercise was trained (before `before`, if given).
std::vector<StrengthSet> lastSets(const Log& log, const std::string& exerciseId,
                                  std::optional<Date> before = std::nullopt);

struct ProgressPoint {
    Date date;
    double value = 0.0;   // best e1RM that day in kg — or best hold in seconds for timed sets
};
// One best point per day, oldest first. Warm-up sets don't count.
std::vector<ProgressPoint> e1rmHistory(const Log& log, const std::string& exerciseId);
std::vector<ProgressPoint> holdHistory(const Log& log, const std::string& exerciseId);

// Ids of the sets that are personal records: the first set of a day whose
// value (e1RM, or seconds for holds) is strictly above every earlier day.
// The first-ever day is not a PR.
std::vector<Id> personalRecords(const Log& log);
bool wouldBePr(const Log& log, const StrengthSet& candidate);

// Sets in the Monday–Sunday week of `anyDay`, per muscle display key.
// Main muscle = 1, helper = 0.5. Warm-ups and unknown exercises are skipped.
std::map<std::string, double> weeklyMuscleSets(const Log& log, const Catalog& catalog, Date anyDay);
// Same rule, added up per skill (a set counts once per skill: 1 if any main
// muscle is in the skill, else 0.5 if a helper is).
std::array<double, kSkillCount> weeklySkillSets(const Log& log, const Catalog& catalog, Date anyDay);

struct VolumeTarget {
    int low = 10;
    int high = 20;
};
enum class VolumeStatus { Below, InRange, Above };
VolumeStatus classify(double sets, VolumeTarget target = {});

// Every day with any activity (set, cardio, mobility), for heat maps and streaks.
// Value = how many kinds of activity that day (1..3).
std::map<long, int> activeDays(const Log& log);

// Live sessions on a day, in time order.
std::vector<Session> sessionsOn(const Log& log, Date day);

} // namespace ironlog::stats

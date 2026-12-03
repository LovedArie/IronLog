#include "core/Stats.h"

#include <algorithm>

namespace ironlog::stats {

namespace {

bool counts(const StrengthSet& s) { return !s.deleted && s.type != "warmup"; }

double valueOf(const StrengthSet& s) {
    return s.timed() ? static_cast<double>(s.seconds) : epleyOneRepMax(s.weightKg(), s.reps);
}

// Bodyweight rep sets have e1RM 0 for every rep count; rank those by reps.
double rankOf(const StrengthSet& s) {
    if (s.timed()) return s.seconds;
    return s.weight > 0 ? epleyOneRepMax(s.weightKg(), s.reps) : s.reps;
}

std::vector<ProgressPoint> history(const Log& log, const std::string& exerciseId, bool timed) {
    std::vector<ProgressPoint> out;
    for (const StrengthSet& s : setsOf(log, exerciseId)) {
        if (!counts(s) || s.timed() != timed) continue;
        const double v = timed ? valueOf(s) : rankOf(s);
        if (!out.empty() && out.back().date == s.date) out.back().value = std::max(out.back().value, v);
        else out.push_back({s.date, v});
    }
    return out;
}

} // namespace

double epleyOneRepMax(double weight, int reps) {
    if (reps <= 1) return weight;
    return weight * (1.0 + reps / 30.0);
}

std::vector<StrengthSet> setsOf(const Log& log, const std::string& exerciseId) {
    std::vector<StrengthSet> out;
    for (const StrengthSet& s : log.sets)
        if (!s.deleted && s.exerciseId == exerciseId) out.push_back(s);
    std::stable_sort(out.begin(), out.end(), earlier<StrengthSet>);
    return out;
}

std::vector<StrengthSet> lastSets(const Log& log, const std::string& exerciseId, std::optional<Date> before) {
    std::vector<StrengthSet> all = setsOf(log, exerciseId);
    if (before)
        all.erase(std::remove_if(all.begin(), all.end(),
                                 [&](const StrengthSet& s) { return s.date >= *before; }),
                  all.end());
    if (all.empty()) return {};
    const Date last = all.back().date;
    std::vector<StrengthSet> out;
    for (const StrengthSet& s : all)
        if (s.date == last && s.type != "warmup") out.push_back(s);
    return out;
}

std::vector<ProgressPoint> e1rmHistory(const Log& log, const std::string& exerciseId) {
    return history(log, exerciseId, false);
}

std::vector<ProgressPoint> holdHistory(const Log& log, const std::string& exerciseId) {
    return history(log, exerciseId, true);
}

std::vector<Id> personalRecords(const Log& log) {
    std::vector<const StrengthSet*> all;
    for (const StrengthSet& s : log.sets)
        if (counts(s)) all.push_back(&s);
    std::stable_sort(all.begin(), all.end(),
                     [](const StrengthSet* a, const StrengthSet* b) { return earlier(*a, *b); });

    struct Best {
        double before = -1.0;   // best of all EARLIER days
        double today = -1.0;    // best so far on the current day
        Date day;
        Id prToday;
        bool any = false;
    };
    std::map<std::string, Best> best;
    std::vector<Id> out;
    auto closeDay = [&](Best& b) {
        if (!b.prToday.empty()) out.push_back(b.prToday);
        b.before = std::max(b.before, b.today);
        b.prToday.clear();
        b.today = -1.0;
    };
    for (const StrengthSet* s : all) {
        Best& b = best[s->exerciseId + (s->timed() ? "#t" : "")];
        if (b.any && s->date != b.day) closeDay(b);
        b.day = s->date;
        const double v = rankOf(*s);
        // Strictly above every earlier day AND above today's sets so far:
        // the badge lands on the day's top set, first one if tied.
        if (b.before >= 0.0 && v > b.before && v > b.today) b.prToday = s->id;
        b.today = std::max(b.today, v);
        b.any = true;
    }
    for (auto& kv : best) closeDay(kv.second);
    return out;
}

bool wouldBePr(const Log& log, const StrengthSet& c) {
    double before = -1.0;
    for (const StrengthSet& s : log.sets) {
        if (!counts(s) || s.exerciseId != c.exerciseId || s.timed() != c.timed()) continue;
        if (s.id == c.id) continue;
        if (s.date > c.date) continue;
        before = std::max(before, rankOf(s));
    }
    return before >= 0.0 && rankOf(c) > before;
}

std::map<std::string, double> weeklyMuscleSets(const Log& log, const Catalog& catalog, Date anyDay) {
    const Date monday = anyDay.mondayOfWeek();
    const Date sunday = monday.addDays(6);
    std::map<std::string, double> out;
    for (const StrengthSet& s : log.sets) {
        if (!counts(s) || s.date < monday || s.date > sunday) continue;
        const Exercise* e = catalog.exercise(s.exerciseId);
        if (!e) continue;
        for (const std::string& m : e->mainMuscles) out[m] += 1.0;
        for (const std::string& m : e->helperMuscles) out[m] += 0.5;
    }
    return out;
}

std::array<double, kSkillCount> weeklySkillSets(const Log& log, const Catalog& catalog, Date anyDay) {
    const Date monday = anyDay.mondayOfWeek();
    const Date sunday = monday.addDays(6);
    std::array<double, kSkillCount> out{};
    for (const StrengthSet& s : log.sets) {
        if (!counts(s) || s.date < monday || s.date > sunday) continue;
        const Exercise* e = catalog.exercise(s.exerciseId);
        if (!e) continue;
        std::array<double, kSkillCount> share{};
        for (const std::string& m : e->helperMuscles)
            share[static_cast<std::size_t>(skillOfMuscle(m))] = 0.5;
        for (const std::string& m : e->mainMuscles)
            share[static_cast<std::size_t>(skillOfMuscle(m))] = 1.0;
        if (e->mainMuscles.empty() && e->helperMuscles.empty())
            share[static_cast<std::size_t>(e->skill)] = 1.0;
        for (std::size_t i = 0; i < kSkillCount; ++i) out[i] += share[i];
    }
    return out;
}

VolumeStatus classify(double sets, VolumeTarget target) {
    if (sets < target.low) return VolumeStatus::Below;
    if (sets > target.high) return VolumeStatus::Above;
    return VolumeStatus::InRange;
}

std::map<long, int> activeDays(const Log& log) {
    std::map<long, int> mask;
    for (const StrengthSet& s : log.sets) if (!s.deleted) mask[s.date.toDayNumber()] |= 1;
    for (const CardioEntry& c : log.cardio) if (!c.deleted) mask[c.date.toDayNumber()] |= 2;
    for (const MobilityEntry& m : log.mobility) if (!m.deleted) mask[m.date.toDayNumber()] |= 4;
    for (auto& kv : mask) {
        int n = 0;
        for (int bit = 1; bit <= 4; bit <<= 1) if (kv.second & bit) ++n;
        kv.second = n;
    }
    return mask;
}

std::vector<Session> sessionsOn(const Log& log, Date day) {
    std::vector<Session> out;
    for (const Session& s : log.sessions)
        if (!s.deleted && s.date == day) out.push_back(s);
    std::stable_sort(out.begin(), out.end(), earlier<Session>);
    return out;
}

} // namespace ironlog::stats

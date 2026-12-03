#include "core/Stretching.h"

#include <algorithm>
#include <cstdlib>

namespace ironlog::stretching {

namespace {

bool inWeek(Date d, Date anyDay) {
    const Date monday = anyDay.mondayOfWeek();
    return d >= monday && d <= monday.addDays(6);
}

// The stretches an entry did: its holds, or the whole routine when the
// entry has no per-stretch detail.
std::vector<std::string> stretchesOf(const MobilityEntry& m, const Catalog& catalog) {
    std::vector<std::string> out;
    for (const auto& kv : m.holds) out.push_back(kv.first);
    if (out.empty())
        if (const Routine* r = catalog.routine(m.routineId)) out = r->stretchIds;
    return out;
}

} // namespace

int clampHold(int seconds) {
    seconds = std::clamp(seconds, kMinHold, kMaxHold);
    return (seconds / kHoldStep) * kHoldStep;
}

std::string holdKey(const std::string& stretchId) { return "hold." + stretchId; }

int holdOf(const Profile& profile, const std::string& stretchId, int defaultHold) {
    const auto it = profile.kv.find(holdKey(stretchId));
    if (it == profile.kv.end()) return clampHold(defaultHold);
    const int v = std::atoi(it->second.c_str());
    return v > 0 ? clampHold(v) : clampHold(defaultHold);
}

std::vector<Step> stepsFor(const Stretch& s, int hold) {
    std::vector<Step> out;
    if (!s.reps.empty() || s.sides.empty()) {
        out.push_back({Phase::Reps, 0, s.reps, 0});
        return out;
    }
    for (std::size_t i = 0; i < s.sides.size(); ++i) {
        if (i > 0) out.push_back({Phase::Switch, kSwitchSeconds, "Switch to " + s.sides[i], static_cast<int>(i)});
        out.push_back({Phase::Hold, hold, s.sides[i], static_cast<int>(i)});
    }
    return out;
}

int stretchSeconds(const Stretch& s, int hold) {
    int total = kNextSeconds;
    for (const Step& step : stepsFor(s, hold)) total += step.phase == Phase::Reps ? kRepSeconds : step.seconds;
    return total;
}

int routineMinutes(const Catalog& catalog, const Profile& profile, const std::vector<std::string>& ids) {
    int total = 0;
    for (const std::string& id : ids)
        if (const Stretch* s = catalog.stretch(id)) total += stretchSeconds(*s, holdOf(profile, id));
    return std::max(ids.empty() ? 0 : 1, (total + 30) / 60);
}

bool countsAsDone(const MobilityEntry& m, const Catalog& catalog) {
    if (m.holds.empty()) return true;
    const Routine* r = catalog.routine(m.routineId);
    if (!r) return true;   // a cool-down: any amount counts
    return m.holds.size() * 2 >= r->stretchIds.size();
}

bool doneOn(const Log& log, const Catalog& catalog, const std::string& routineId, Date day) {
    for (const MobilityEntry& m : log.mobility)
        if (!m.deleted && m.date == day && m.routineId == routineId && countsAsDone(m, catalog)) return true;
    return false;
}

std::array<bool, 7> lastSevenDays(const Log& log, const Catalog& catalog, Date today) {
    std::array<bool, 7> out{};
    for (int i = 0; i < 7; ++i)
        out[static_cast<std::size_t>(i)] = doneOn(log, catalog, "morning", today.addDays(i - 6));
    return out;
}

std::set<std::string> areasThisWeek(const Log& log, const Catalog& catalog, Date anyDay) {
    std::set<std::string> out;
    for (const MobilityEntry& m : log.mobility) {
        if (m.deleted || !inWeek(m.date, anyDay)) continue;
        for (const std::string& id : stretchesOf(m, catalog))
            if (const Stretch* s = catalog.stretch(id)) out.insert(s->area);
    }
    return out;
}

std::vector<std::string> coolDownPicks(const Log& log, const Catalog& catalog, Date today) {
    const Routine* addons = catalog.routine("addons");
    if (!addons) return {};
    const std::size_t want = static_cast<std::size_t>(kCoolDownPicks);
    const std::set<std::string> covered = areasThisWeek(log, catalog, today);
    std::vector<std::string> out;
    for (const std::string& id : addons->stretchIds) {
        const Stretch* s = catalog.stretch(id);
        if (!s || covered.count(s->area)) continue;
        out.push_back(id);
        if (out.size() == want) return out;
    }
    // Everything covered already: still offer a short cool-down.
    for (const std::string& id : addons->stretchIds) {
        if (out.size() == want) break;
        if (catalog.stretch(id) && std::find(out.begin(), out.end(), id) == out.end()) out.push_back(id);
    }
    return out;
}

std::vector<std::string> routineIds(const Log& log, const Catalog& catalog, const std::string& routineId, Date today) {
    if (routineId == "cooldown") return coolDownPicks(log, catalog, today);
    const Routine* r = catalog.routine(routineId);
    return r ? r->stretchIds : std::vector<std::string>{};
}

std::vector<Reach> reachHistory(const Log& log) {
    std::vector<Reach> out;
    for (const MobilityEntry& m : log.mobility)
        if (!m.deleted && m.reachRight >= 0 && m.reachLeft >= 0) out.push_back({m.date, m.reachRight, m.reachLeft});
    std::stable_sort(out.begin(), out.end(), [](const Reach& a, const Reach& b) { return a.date < b.date; });
    return out;
}

std::optional<Reach> lastReach(const Log& log, Date before) {
    std::optional<Reach> best;
    for (const Reach& r : reachHistory(log))
        if (r.date < before) best = r;
    return best;
}

bool reachDue(const Log& log, Date today) {
    for (const Reach& r : reachHistory(log))
        if (inWeek(r.date, today)) return false;
    return true;
}

} // namespace ironlog::stretching

#include "core/Sync.h"

#include <algorithm>
#include <map>
#include <sstream>
#include <utility>

namespace ironlog::sync {

namespace {

// ---- a fingerprint per record: every field, as text -----------------------
// Used to tell "same content" from "different content" and to break ties the
// same way on every device (the larger fingerprint wins).
class Fp {
public:
    Fp& operator<<(const std::string& s) { m_out << s.size() << ':' << s << '|'; return *this; }
    Fp& operator<<(const char* s) { return *this << std::string(s); }
    Fp& operator<<(int v) { m_out << v << '|'; return *this; }
    Fp& operator<<(bool v) { m_out << (v ? 'T' : 'F') << '|'; return *this; }
    Fp& operator<<(double v) { m_out << v << '|'; return *this; }
    Fp& operator<<(Date d) { m_out << d.toDayNumber() << '|'; return *this; }
    Fp& operator<<(Unit u) { return *this << toString(u); }
    Fp& operator<<(const std::vector<std::string>& v) { for (const auto& s : v) *this << s; m_out << ';'; return *this; }
    Fp& operator<<(const std::vector<int>& v) { for (int i : v) *this << i; m_out << ';'; return *this; }
    Fp& operator<<(const std::vector<double>& v) { for (double d : v) *this << d; m_out << ';'; return *this; }
    template <typename V>
    Fp& operator<<(const std::map<std::string, V>& m) { for (const auto& kv : m) *this << kv.first << kv.second; m_out << ';'; return *this; }
    std::string str() const { return m_out.str(); }

private:
    std::ostringstream m_out;
};

Fp& base(Fp& f, const Meta& m) { return f << m.deleted; }

std::string print(const Session& r) { Fp f; base(f, r) << r.date << r.minute << r.title << r.kind << r.minutes << r.situation << r.place; return f.str(); }
std::string print(const StrengthSet& r) { Fp f; base(f, r) << r.date << r.minute << r.sessionId << r.exerciseId << r.weight << r.unit << r.reps << r.seconds << r.rir << r.type << r.note; return f.str(); }
std::string print(const CardioEntry& r) { Fp f; base(f, r) << r.date << r.minute << r.sessionId << r.kind << r.minutes << r.speedKmh << r.incline << r.zone << r.feel; return f.str(); }
std::string print(const MobilityEntry& r) { Fp f; base(f, r) << r.date << r.minute << r.routineId << r.minutes << r.holds << r.reachRight << r.reachLeft; return f.str(); }
std::string print(const BodyCheckIn& r) { Fp f; base(f, r) << r.date << r.bodyweight << r.unit << r.waistCm; return f.str(); }
std::string print(const ProgressPhoto& r) { Fp f; base(f, r) << r.date << r.pose << r.fileRef << r.previewRef << r.checkInId; return f.str(); }
std::string print(const SessionReview& r) { Fp f; base(f, r) << r.date << r.sessionId << r.overall << r.energy << r.joints << r.note << r.prefilled; return f.str(); }
std::string print(const GameModeChange& r) { Fp f; base(f, r) << r.date << r.on; return f.str(); }
std::string print(const PausePeriod& r) { Fp f; base(f, r) << r.start << r.end << r.reason; return f.str(); }
std::string print(const RestTokenUse& r) { Fp f; base(f, r) << r.week; return f.str(); }
std::string print(const UserReward& r) { Fp f; base(f, r) << r.text << r.since; return f.str(); }
std::string print(const Limitation& r) { Fp f; base(f, r) << toString(r.joint) << toString(r.side) << r.stage << r.since << r.note; return f.str(); }
std::string print(const PainReport& r) { Fp f; base(f, r) << r.date << r.minute << toString(r.kind) << toString(r.joint) << toString(r.side) << r.level << r.exerciseId << r.flags; return f.str(); }
std::string print(const GoalTest& r) { Fp f; base(f, r) << r.date << r.testId << r.value << r.unit; return f.str(); }
std::string print(const TriggerResponse& r) { Fp f; base(f, r) << r.date << r.triggerId << r.accepted; return f.str(); }

std::string print(const Profile& p) {
    Fp f;
    f << p.onboarded << p.goalProgram << p.units << p.days;
    for (const auto& kv : p.equipment) f << kv.first << kv.second.dumbbells << kv.second.other;
    f << p.smallSpace << p.quietOnly << p.sport << p.sportDays << p.lastTrained << p.rampStart << p.kv;
    return f.str();
}

// ---- where a record sits in time: day, then minute -------------------------
using When = std::pair<long, int>;
When when(const Session& r) { return {r.date.toDayNumber(), r.minute}; }
When when(const StrengthSet& r) { return {r.date.toDayNumber(), r.minute}; }
When when(const CardioEntry& r) { return {r.date.toDayNumber(), r.minute}; }
When when(const MobilityEntry& r) { return {r.date.toDayNumber(), r.minute}; }
When when(const PainReport& r) { return {r.date.toDayNumber(), r.minute}; }
When when(const BodyCheckIn& r) { return {r.date.toDayNumber(), 0}; }
When when(const ProgressPhoto& r) { return {r.date.toDayNumber(), 0}; }
When when(const SessionReview& r) { return {r.date.toDayNumber(), 0}; }
When when(const GameModeChange& r) { return {r.date.toDayNumber(), 0}; }
When when(const PausePeriod& r) { return {r.start.toDayNumber(), 0}; }
When when(const RestTokenUse& r) { return {r.week.toDayNumber(), 0}; }
When when(const UserReward& r) { return {r.since.toDayNumber(), 0}; }
When when(const Limitation& r) { return {r.since.toDayNumber(), 0}; }
When when(const GoalTest& r) { return {r.date.toDayNumber(), 0}; }
When when(const TriggerResponse& r) { return {r.date.toDayNumber(), 0}; }

// True when `a` should win over `b` (same id). Newer wins; on an exact tie
// the tombstone wins, then the larger fingerprint — never "whoever is local".
template <typename T>
bool wins(const T& a, const T& b) {
    if (a.updatedAt != b.updatedAt) return a.updatedAt > b.updatedAt;
    if (a.deleted != b.deleted) return a.deleted;
    return print(a) >= print(b);
}

template <typename T>
std::vector<T> mergeType(const char* type, const std::vector<T>& local, const std::vector<T>& remote,
                         long long lastSyncedAt, MergeResult& result) {
    std::map<Id, T> byId;
    // A copy may hold the same id twice (it shouldn't); keep its best one.
    for (const T& r : local) {
        const auto it = byId.find(r.id);
        if (it == byId.end()) byId.emplace(r.id, r);
        else if (wins(r, it->second)) it->second = r;
    }
    // What the local copy had before the remote was looked at.
    const std::map<Id, T> mine = byId;
    std::map<Id, bool> counted;
    for (const T& r : remote) {
        const auto local0 = mine.find(r.id);
        const auto it = byId.find(r.id);
        if (it == byId.end()) {
            byId.emplace(r.id, r);
            counted[r.id] = true;
            ++result.fromRemote;
            continue;
        }
        const bool same = print(it->second) == print(r);
        if (same) {
            // Same content: keep the newer stamp so both sides agree.
            if (r.updatedAt > it->second.updatedAt) it->second.updatedAt = r.updatedAt;
            continue;
        }
        if (local0 != mine.end() && !counted.count(r.id)) {
            const T& l = local0->second;
            const bool tie = l.updatedAt == r.updatedAt;
            const bool bothChanged = lastSyncedAt >= 0 && l.updatedAt > lastSyncedAt && r.updatedAt > lastSyncedAt;
            if (tie || bothChanged) result.conflicts.push_back({type, r.id});
        }
        if (wins(r, it->second)) {
            if (!counted.count(r.id)) ++result.fromRemote;
            it->second = r;
        }
        counted[r.id] = true;
    }
    std::vector<T> out;
    out.reserve(byId.size());
    for (auto& kv : byId) out.push_back(std::move(kv.second));   // map order = by id
    // Stable order on every device: by day, then time, then id.
    std::stable_sort(out.begin(), out.end(), [](const T& a, const T& b) { return when(a) < when(b); });
    return out;
}

} // namespace

MergeResult merge(const Log& local, const Log& remote, long long lastSyncedAt) {
    MergeResult result;
    Log& out = result.log;

    const std::string mine = print(local.profile), theirs = print(remote.profile);
    bool remoteProfile = false;
    if (mine != theirs) {
        if (local.profile.updatedAt != remote.profile.updatedAt) {
            remoteProfile = remote.profile.updatedAt > local.profile.updatedAt;
            if (lastSyncedAt >= 0 && local.profile.updatedAt > lastSyncedAt && remote.profile.updatedAt > lastSyncedAt)
                result.conflicts.push_back({"profile", ""});
        } else {
            remoteProfile = theirs > mine;
            result.conflicts.push_back({"profile", ""});
        }
    }
    out.profile = remoteProfile ? remote.profile : local.profile;
    out.profile.updatedAt = std::max(local.profile.updatedAt, remote.profile.updatedAt);

#define IRONLOG_MERGE(field) out.field = mergeType(#field, local.field, remote.field, lastSyncedAt, result)
    IRONLOG_MERGE(sessions);
    IRONLOG_MERGE(sets);
    IRONLOG_MERGE(cardio);
    IRONLOG_MERGE(mobility);
    IRONLOG_MERGE(checkIns);
    IRONLOG_MERGE(photos);
    IRONLOG_MERGE(reviews);
    IRONLOG_MERGE(gameModes);
    IRONLOG_MERGE(pauses);
    IRONLOG_MERGE(tokenUses);
    IRONLOG_MERGE(rewards);
    IRONLOG_MERGE(limitations);
    IRONLOG_MERGE(pain);
    IRONLOG_MERGE(goalTests);
    IRONLOG_MERGE(triggers);
#undef IRONLOG_MERGE
    return result;
}

} // namespace ironlog::sync

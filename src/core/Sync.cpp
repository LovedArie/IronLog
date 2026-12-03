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
    // What the REMOTE copy lacks: a record it doesn't have, or one whose
    // winning content differs from its own. That decides whether to upload.
    std::map<Id, const T*> theirs;
    for (const T& r : remote) {
        const auto it = theirs.find(r.id);
        if (it == theirs.end() || wins(r, *it->second)) theirs[r.id] = &r;
    }
    for (const auto& kv : byId) {
        const auto it = theirs.find(kv.first);
        if (it == theirs.end() || print(*it->second) != print(kv.second)) ++result.fromLocal;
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
    if (print(out.profile) != theirs) ++result.fromLocal;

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


// ---- every local edit is a new edit (ADR-034) -------------------------------

namespace {

// A stamp that beats `old` even if this device's clock is behind.
long long newerThan(long long old, long long nowMs) { return std::max(nowMs, old + 1); }

template <typename T>
void stampType(const std::vector<T>& before, std::vector<T>& after, long long nowMs,
               const std::function<Id()>& newId) {
    std::map<Id, const T*> old;
    for (const T& r : before) old[r.id] = &r;
    std::map<Id, bool> seen;
    for (T& r : after) {
        if (r.id.empty()) r.id = newId();
        seen[r.id] = true;
        const auto it = old.find(r.id);
        if (it == old.end()) {
            r.updatedAt = std::max(r.updatedAt, nowMs);                       // brand new
        } else if (print(*it->second) != print(r)) {
            r.updatedAt = newerThan(it->second->updatedAt, nowMs);            // changed
        }
    }
    // A record that vanished becomes a tombstone, so the delete can travel.
    for (const T& r : before) {
        if (seen.count(r.id)) continue;
        T tomb = r;
        if (!tomb.deleted) {
            tomb.deleted = true;
            tomb.updatedAt = newerThan(r.updatedAt, nowMs);
        }
        after.push_back(std::move(tomb));
        seen[r.id] = true;
    }
}

template <typename T>
void revertType(std::vector<T>& current, const std::vector<T>& from, const std::vector<T>& to) {
    std::map<Id, const T*> f, t;
    for (const T& r : from) f[r.id] = &r;
    for (const T& r : to) t[r.id] = &r;
    std::map<Id, bool> ids;
    for (const auto& kv : f) ids[kv.first] = true;
    for (const auto& kv : t) ids[kv.first] = true;
    for (const auto& kv : ids) {
        const Id& id = kv.first;
        const auto fi = f.find(id), ti = t.find(id);
        const bool inFrom = fi != f.end(), inTo = ti != t.end();
        if (inFrom && inTo && print(*fi->second) == print(*ti->second)) continue;   // untouched
        const auto cur = std::find_if(current.begin(), current.end(), [&](const T& r) { return r.id == id; });
        if (inTo) {
            if (cur != current.end()) *cur = *ti->second;
            else current.push_back(*ti->second);
        } else if (cur != current.end()) {
            cur->deleted = true;                                  // `to` never had it
        }
    }
}

template <typename T>
void dropDemo(std::vector<T>& v) {
    v.erase(std::remove_if(v.begin(), v.end(), [](const T& r) { return r.id.rfind("demo-", 0) == 0; }), v.end());
}

template <typename T>
bool anyDemo(const std::vector<T>& v) {
    return std::any_of(v.begin(), v.end(), [](const T& r) { return r.id.rfind("demo-", 0) == 0; });
}

} // namespace

// Every record vector in the log, in one list, so no function forgets one.
#define IRONLOG_EACH_TYPE(X) X(sessions) X(sets) X(cardio) X(mobility) X(checkIns) X(photos) \
    X(reviews) X(gameModes) X(pauses) X(tokenUses) X(rewards) X(limitations) X(pain) X(goalTests) X(triggers)

Log stampChanges(const Log& before, Log after, long long nowMs, const std::function<Id()>& newId) {
    if (print(before.profile) != print(after.profile))
        after.profile.updatedAt = newerThan(before.profile.updatedAt, nowMs);
#define IRONLOG_STAMP(field) stampType(before.field, after.field, nowMs, newId);
    IRONLOG_EACH_TYPE(IRONLOG_STAMP)
#undef IRONLOG_STAMP
    return after;
}

Log revert(const Log& current, const Log& from, const Log& to) {
    Log out = current;
    if (print(from.profile) != print(to.profile)) out.profile = to.profile;
#define IRONLOG_REVERT(field) revertType(out.field, from.field, to.field);
    IRONLOG_EACH_TYPE(IRONLOG_REVERT)
#undef IRONLOG_REVERT
    return out;
}

bool hasDemo(const Log& log) {
    bool any = false;
#define IRONLOG_ANY(field) any = any || anyDemo(log.field);
    IRONLOG_EACH_TYPE(IRONLOG_ANY)
#undef IRONLOG_ANY
    return any;
}

Log withoutDemo(Log log) {
#define IRONLOG_DROP(field) dropDemo(log.field);
    IRONLOG_EACH_TYPE(IRONLOG_DROP)
#undef IRONLOG_DROP
    return log;
}

#undef IRONLOG_EACH_TYPE

} // namespace ironlog::sync

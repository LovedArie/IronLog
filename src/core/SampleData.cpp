#include "core/SampleData.h"

#include <algorithm>
#include <string>

namespace ironlog {

namespace {

struct Builder {
    Log log;
    int counter = 0;

    template <typename T>
    T stamp(T r, Date d) {
        r.id = "demo-" + std::to_string(++counter);
        r.updatedAt = d.toDayNumber() * 86400000LL;
        return r;
    }

    Id session(Date d, int minute, const std::string& title, const std::string& kind, int minutes) {
        Session s;
        s.date = d; s.minute = minute; s.title = title; s.kind = kind; s.minutes = minutes;
        s.situation = "normal"; s.place = "home";
        s = stamp(s, d);
        log.sessions.push_back(s);
        return s.id;
    }

    void sets(Date d, int minute, const Id& sid, const std::string& ex, double lb, int n, int reps, int lastReps) {
        for (int i = 0; i < n; ++i) {
            StrengthSet s;
            s.date = d; s.minute = minute + i * 3; s.sessionId = sid; s.exerciseId = ex;
            s.weight = lb; s.unit = Unit::Lb; s.reps = (i == n - 1) ? lastReps : reps;
            log.sets.push_back(stamp(s, d));
        }
    }

    void holds(Date d, int minute, const Id& sid, const std::string& ex, int n, int sec, int lastSec) {
        for (int i = 0; i < n; ++i) {
            StrengthSet s;
            s.date = d; s.minute = minute + i * 2; s.sessionId = sid; s.exerciseId = ex;
            s.seconds = (i == n - 1) ? lastSec : sec;
            log.sets.push_back(stamp(s, d));
        }
    }
};

} // namespace

Profile defaultProfile() {
    Profile p;
    p.goalProgram = "general";
    p.units = Unit::Lb;
    p.days = {0, 2, 4};
    p.equipment["home"] = {{5, 10, 15, 20, 25}, {"Bands", "Mat", "Treadmill", "Bench", "Pull-up bar"}};
    p.equipment["gym"] = {{5, 10, 15, 20, 25, 30, 35, 40, 45, 50}, {"Barbell", "Cables", "Machines", "Bench", "Box", "Mat", "Treadmill"}};
    p.equipment["limited"] = {{}, {"Mat"}};
    return p;
}

Log makeSampleLog(Date today) {
    Builder b;
    Profile& p = b.log.profile;
    p = defaultProfile();
    p.onboarded = true;
    p.goalProgram = "badminton";
    p.sport = "badminton";
    p.sportDays = {5};
    p.updatedAt = today.addDays(-56).toDayNumber() * 86400000LL;

    const Date start = today.mondayOfWeek().addDays(-7 * 7);   // Monday, 8 weeks back
    bool nextIsA = true;

    for (Date d = start; d < today; d = d.addDays(1)) {
        const int wd = d.weekday();                 // 0 = Monday
        const int week = static_cast<int>((d.toDayNumber() - start.toDayNumber()) / 7);   // 0..7
        const int step = week / 2;                  // loads go up every 2 weeks

        // Strength: Monday, Wednesday, Friday — A and B take turns.
        if (wd == 0 || wd == 2 || wd == 4) {
            if (nextIsA) {
                const Id sid = b.session(d, 18 * 60, "Strength A · home", "strength", 44);
                b.sets(d, 18 * 60 + 6, sid, "boxsquat", 10 + 5 * std::min(step, 2), 3, 8 + (week % 2) * 2, 8);
                b.sets(d, 18 * 60 + 18, sid, "dbbench", 15 + 5 * std::min(step, 2), 3, 9 + (week % 2), 8 + (week % 2));
                b.sets(d, 18 * 60 + 28, sid, "dbrow", 15 + 5 * std::min(step, 2), 3, 10, 9);
                b.holds(d, 18 * 60 + 38, sid, "plank", 3, 20 + 5 * std::min(step, 2), 15 + 5 * std::min(step, 2));
            } else {
                const Id sid = b.session(d, 18 * 60, "Strength B · home", "strength", 42);
                b.sets(d, 18 * 60 + 6, sid, "rdl", 10 + 5 * std::min(step, 2), 3, 10 + (week % 2) * 2, 10);
                b.sets(d, 18 * 60 + 16, sid, "pushup", 0, 3, 8 + step, 7 + step);
                b.sets(d, 18 * 60 + 26, sid, "stepup", 0, 3, 8 + (week % 2) * 2, 8);
                b.sets(d, 18 * 60 + 34, sid, "ringrow", 0, 3, 8 + step, 7 + step);
                b.holds(d, 18 * 60 + 40, sid, "sideplank", 2, 15 + 5 * std::min(step, 1), 15);
            }
            nextIsA = !nextIsA;
        }

        // Zone 2 walk on Tuesday and Thursday; the program adds minutes, then speed.
        if (wd == 1 || wd == 3) {
            const Id sid = b.session(d, 7 * 60 + 30, "Zone 2 walk", "cardio", 25 + 5 * std::min(step, 3) + 10);
            CardioEntry c;
            c.date = d; c.minute = 7 * 60 + 30; c.sessionId = sid; c.kind = "treadmill";
            c.minutes = 25 + 5 * std::min(step, 3);
            c.speedKmh = 4.5; c.incline = 5; c.zone = "zone2";
            c.feel = week < 2 ? "right" : "";
            b.log.cardio.push_back(b.stamp(c, d));
        }

        // Badminton on Saturday.
        if (wd == 5) {
            const Id sid = b.session(d, 10 * 60, "Badminton", "sport", 60);
            CardioEntry c;
            c.date = d; c.minute = 10 * 60; c.sessionId = sid; c.kind = "badminton";
            c.minutes = 60; c.zone = "hard";
            b.log.cardio.push_back(b.stamp(c, d));
        }

        // Morning stretch most days (not every day: real life).
        // Sundays always: that's the morning of the weekly reach test.
        if (wd == 6 || (wd != 3 && (d.toDayNumber() % 11) != 5)) {
            MobilityEntry m;
            m.date = d; m.minute = 7 * 60; m.routineId = "morning"; m.minutes = 12;
            if (wd == 6) {   // weekly reach test, getting closer
                m.reachRight = 18 - week;
                m.reachLeft = 24 - week;
            }
            b.log.mobility.push_back(b.stamp(m, d));
        }

        // Sunday: body check-in and the weekly 0–10 rating of the knee.
        if (wd == 6) {
            BodyCheckIn c;
            c.date = d; c.bodyweight = 182.0 - 0.5 * week; c.unit = Unit::Lb; c.waistCm = 86.0 - 0.3 * week;
            b.log.checkIns.push_back(b.stamp(c, d));

            PainReport r;
            r.date = d; r.minute = 9 * 60; r.kind = PainKind::WeeklyRating;
            r.joint = Joint::Knee; r.side = Side::Right; r.level = std::max(1, 3 - week / 3);
            b.log.pain.push_back(b.stamp(r, d));
        }
    }

    // A knee that needs care: right knee, stage 2, since the start.
    Limitation knee;
    knee.joint = Joint::Knee; knee.side = Side::Right; knee.stage = 2; knee.since = start;
    b.log.limitations.push_back(b.stamp(knee, start));

    // One twinge during a session 11 days ago, settled the next morning.
    {
        const Date d = today.addDays(-11);
        PainReport r;
        r.date = d; r.minute = 18 * 60 + 30; r.kind = PainKind::Session;
        r.joint = Joint::Knee; r.side = Side::Right; r.level = 4; r.exerciseId = "stepup";
        b.log.pain.push_back(b.stamp(r, d));
        PainReport m;
        m.date = d.addDays(1); m.minute = 8 * 60; m.kind = PainKind::NextMorning;
        m.joint = Joint::Knee; m.side = Side::Right; m.level = 2;
        b.log.pain.push_back(b.stamp(m, d.addDays(1)));
    }

    // Goal tests 4 weeks ago.
    {
        const Date d = today.addDays(-28);
        const struct { const char* id; double v; const char* unit; } tests[] = {
            {"gassed", 25, "min"}, {"balance-right", 30, "s"}, {"balance-left", 30, "s"}};
        for (const auto& t : tests) {
            GoalTest g;
            g.date = d; g.testId = t.id; g.value = t.v; g.unit = t.unit;
            b.log.goalTests.push_back(b.stamp(g, d));
        }
    }

    UserReward reward;
    reward.text = "movie night"; reward.since = start;
    b.log.rewards.push_back(b.stamp(reward, start));

    p.kv["cardio.speedKmh"] = "4.5";
    p.kv["cardio.incline"] = "5";
    p.kv["cardio.baseDate"] = start.toIso();
    return b.log;
}

} // namespace ironlog

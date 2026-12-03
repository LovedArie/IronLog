#include "core/Csv.h"

#include <algorithm>
#include <cstdio>
#include <map>

namespace ironlog::csv {

namespace {

// Builds one file line by line.
struct Sheet {
    File file;
    Sheet(const char* name, const char* header) {
        file.name = name;
        file.text = std::string(header) + "\n";
    }
    void row(const std::vector<std::string>& cells) {
        for (std::size_t i = 0; i < cells.size(); ++i) {
            if (i) file.text += ',';
            file.text += cell(cells[i]);
        }
        file.text += '\n';
        ++file.rows;
    }
};

// Live records, oldest first (by day, then time).
template <typename T>
std::vector<const T*> ordered(const std::vector<T>& all) {
    std::vector<const T*> out;
    for (const T& r : all)
        if (!r.deleted) out.push_back(&r);
    std::stable_sort(out.begin(), out.end(), [](const T* a, const T* b) { return earlier(*a, *b); });
    return out;
}

// Live records that only have a day, oldest first.
template <typename T>
std::vector<const T*> orderedByDay(const std::vector<T>& all) {
    std::vector<const T*> out;
    for (const T& r : all)
        if (!r.deleted) out.push_back(&r);
    std::stable_sort(out.begin(), out.end(), [](const T* a, const T* b) { return a->date < b->date; });
    return out;
}

std::string optional(int v, int none) { return v == none ? "" : std::to_string(v); }
std::string optional(double v) { return v == 0.0 ? "" : number(v); }

} // namespace

std::string cell(const std::string& value) {
    if (value.find_first_of(",\"\r\n") == std::string::npos) return value;
    std::string out = "\"";
    for (char c : value) {
        if (c == '"') out += '"';
        out += c;
    }
    return out + "\"";
}

std::string timeOf(int minute) {
    minute = std::clamp(minute, 0, 1439);
    char buf[16];
    std::snprintf(buf, sizeof buf, "%02d:%02d", minute / 60, minute % 60);
    return buf;
}

std::string number(double value) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.3f", value);
    std::string s = buf;
    s.erase(s.find_last_not_of('0') + 1);
    if (!s.empty() && s.back() == '.') s.pop_back();
    return s;
}

File sets(const Log& log, const Catalog& catalog) {
    // The spec's columns first (AC-5); seconds and type were added for timed and warm-up sets.
    Sheet sheet("sets.csv", "date,time,exercise,set,weight,unit,reps,rir,note,seconds,type");
    std::map<std::string, int> counter;   // set number per day + session + exercise
    for (const StrengthSet* s : ordered(log.sets)) {
        const int n = ++counter[s->date.toIso() + "|" + s->sessionId + "|" + s->exerciseId];
        sheet.row({s->date.toIso(), timeOf(s->minute), catalog.exerciseName(s->exerciseId), std::to_string(n),
                   number(s->weight), toString(s->unit), optional(s->reps, 0), optional(s->rir, -1), s->note,
                   optional(s->seconds, 0), s->type});
    }
    return sheet.file;
}

File cardio(const Log& log) {
    Sheet sheet("cardio.csv", "date,time,kind,minutes,speed_kmh,incline_percent,zone,feel");
    for (const CardioEntry* c : ordered(log.cardio))
        sheet.row({c->date.toIso(), timeOf(c->minute), c->kind, std::to_string(c->minutes), optional(c->speedKmh),
                   optional(c->incline), c->zone, c->feel});
    return sheet.file;
}

File stretching(const Log& log) {
    Sheet sheet("stretching.csv", "date,time,routine,minutes,reach_right_cm,reach_left_cm");
    for (const MobilityEntry* m : ordered(log.mobility))
        sheet.row({m->date.toIso(), timeOf(m->minute), m->routineId, std::to_string(m->minutes),
                   optional(m->reachRight, -1), optional(m->reachLeft, -1)});
    return sheet.file;
}

File checkIns(const Log& log) {
    Sheet sheet("body-check-ins.csv", "date,weight,unit,waist_cm");
    for (const BodyCheckIn* c : orderedByDay(log.checkIns))
        sheet.row({c->date.toIso(), number(c->bodyweight), toString(c->unit), optional(c->waistCm)});
    return sheet.file;
}

File pain(const Log& log, const Catalog& catalog) {
    Sheet sheet("pain-reports.csv", "date,time,kind,joint,side,level,exercise,red_flags");
    for (const PainReport* p : ordered(log.pain)) {
        std::string flags;
        for (const std::string& f : p->flags) flags += (flags.empty() ? "" : "; ") + f;
        sheet.row({p->date.toIso(), timeOf(p->minute), toString(p->kind), toString(p->joint), toString(p->side),
                   std::to_string(p->level), p->exerciseId.empty() ? "" : catalog.exerciseName(p->exerciseId), flags});
    }
    return sheet.file;
}

File sessions(const Log& log) {
    Sheet sheet("sessions.csv", "date,time,title,kind,minutes,situation,place");
    for (const Session* s : ordered(log.sessions))
        sheet.row({s->date.toIso(), timeOf(s->minute), s->title, s->kind, optional(s->minutes, 0), s->situation, s->place});
    return sheet.file;
}

File goalTests(const Log& log) {
    Sheet sheet("goal-tests.csv", "date,test,value,unit");
    for (const GoalTest* g : orderedByDay(log.goalTests))
        sheet.row({g->date.toIso(), g->testId, number(g->value), g->unit});
    return sheet.file;
}

std::vector<File> exportAll(const Log& log, const Catalog& catalog) {
    return {sets(log, catalog), cardio(log), stretching(log), checkIns(log), pain(log, catalog), sessions(log),
            goalTests(log)};
}

} // namespace ironlog::csv

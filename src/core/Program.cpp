#include "core/Program.h"

#include <algorithm>

namespace ironlog {

stats::VolumeTarget Program::targetFor(const std::string& muscleKey) const {
    const auto it = muscleTargets.find(muscleKey);
    return it == muscleTargets.end() ? defaultTarget : it->second;
}

int Program::count(const std::string& kind) const {
    return static_cast<int>(std::count_if(week.begin(), week.end(),
                                          [&](const PlannedSession& s) { return s.kind == kind; }));
}

namespace program {

namespace {

std::vector<const Session*> sessionsOfKind(const Log& log, const std::string& kind) {
    std::vector<const Session*> out;
    for (const Session& s : log.sessions)
        if (!s.deleted && s.kind == kind) out.push_back(&s);
    std::stable_sort(out.begin(), out.end(), [](const Session* a, const Session* b) { return earlier(*a, *b); });
    return out;
}

} // namespace

std::string slotOf(const std::string& title) {
    const std::string key = "Strength ";
    const auto at = title.find(key);
    if (at == std::string::npos || at + key.size() >= title.size()) return "";
    const char c = title[at + key.size()];
    return (c >= 'A' && c <= 'Z') ? std::string(1, c) : "";
}

std::string nextSlot(const Program& p, const Log& log, Date today) {
    if (p.slotOrder.empty()) return "A";
    std::string last;
    for (const Session* s : sessionsOfKind(log, "strength")) {
        if (s->date > today) break;
        const std::string slot = slotOf(s->title);
        if (!slot.empty()) last = slot;
    }
    const auto it = std::find(p.slotOrder.begin(), p.slotOrder.end(), last);
    if (it == p.slotOrder.end()) return p.slotOrder.front();
    return p.slotOrder[static_cast<std::size_t>(it - p.slotOrder.begin() + 1) % p.slotOrder.size()];
}

int doneInWeek(const Log& log, const std::string& kind, Date anyDay) {
    const Date monday = anyDay.mondayOfWeek();
    const Date sunday = monday.addDays(6);
    int n = 0;
    for (const Session& s : log.sessions)
        if (!s.deleted && s.kind == kind && s.date >= monday && s.date <= sunday) ++n;
    return n;
}

std::vector<WeekItem> weekStatus(const Program& p, const Log& log, Date anyDay) {
    const Date monday = anyDay.mondayOfWeek();
    const Date sunday = monday.addDays(6);

    // This week's done sessions per kind, oldest first, and the slot the
    // week started on (so pending items can be named A / B in turn).
    std::map<std::string, std::vector<const Session*>> done;
    for (const std::string kind : {"strength", "cardio"})
        for (const Session* s : sessionsOfKind(log, kind))
            if (s->date >= monday && s->date <= sunday) done[kind].push_back(s);

    std::string slot = nextSlot(p, log, monday.addDays(-1));
    auto advance = [&](const std::string& from) {
        const auto it = std::find(p.slotOrder.begin(), p.slotOrder.end(), from);
        if (it == p.slotOrder.end() || p.slotOrder.empty()) return from;
        return p.slotOrder[static_cast<std::size_t>(it - p.slotOrder.begin() + 1) % p.slotOrder.size()];
    };

    std::map<std::string, std::size_t> used;
    std::vector<WeekItem> out;
    for (const PlannedSession& planned : p.week) {
        WeekItem item;
        item.kind = planned.kind;
        item.title = planned.title;
        const std::size_t i = used[planned.kind]++;
        const auto& mine = done[planned.kind];
        item.done = i < mine.size();
        if (planned.kind == "strength") {
            const std::string doneSlot = item.done ? slotOf(mine[i]->title) : "";
            const std::string shown = doneSlot.empty() ? slot : doneSlot;
            item.title = planned.title + " " + shown;
            slot = advance(shown);
        }
        out.push_back(item);
    }
    return out;
}

} // namespace program
} // namespace ironlog

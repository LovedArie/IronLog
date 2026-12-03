#include "core/Prehab.h"

#include <algorithm>
#include <cctype>

namespace ironlog::prehab {

namespace {

std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

// Keep only what exists in the catalog and passes the safety filter.
std::vector<Item> safeItems(const BlockDef& def, const body::State& state, const Catalog& catalog) {
    std::vector<Item> out;
    for (const Item& item : def.items) {
        const Exercise* e = catalog.exercise(item.exerciseId);
        if (e && body::fits(*e, state).ok) out.push_back(item);
    }
    return out;
}

Block make(const BlockDef& def, std::vector<Item> items, const Data& data, const std::string& reason, bool staged) {
    Block b;
    b.valid = true;
    b.id = def.id;
    b.title = staged ? def.title + " · stage " + std::to_string(def.stage) : def.title;
    b.reason = reason;
    b.stage = staged ? def.stage : 0;
    // Minutes shrink with the items the filter took out.
    b.minutes = def.items.empty() ? def.minutes
        : std::max(1, static_cast<int>(static_cast<std::size_t>(def.minutes) * items.size() / def.items.size()));
    b.weeklyTarget = data.weeklyTarget;
    b.items = std::move(items);
    return b;
}

} // namespace

Block buildBlock(const body::State& state, const std::string& sport, const Catalog& catalog, const Data& data) {
    for (int j = 0; j < kJointCount; ++j) {
        const Joint joint = static_cast<Joint>(j);
        const body::JointState& js = state.at(joint);
        if (!js.limited || js.redFlag) continue;
        const BlockDef* best = nullptr;
        for (const BlockDef& def : data.blocks) {
            if (def.joint != toString(joint) || def.stage > js.stage) continue;
            if (!best || def.stage > best->stage) best = &def;
        }
        if (!best) continue;
        std::vector<Item> items = safeItems(*best, state, catalog);
        if (items.size() < kMinItems) continue;
        return make(*best, std::move(items), data, "For your " + lower(toString(joint)), true);
    }
    if (!sport.empty()) {
        for (const BlockDef& def : data.blocks) {
            if (def.sport != sport) continue;
            std::vector<Item> items = safeItems(def, state, catalog);
            if (items.size() < kMinItems) continue;
            return make(def, std::move(items), data, "For " + sport, false);
        }
    }
    return {};
}

int doneThisWeek(const Log& log, Date anyDay) {
    const Date monday = anyDay.mondayOfWeek();
    const Date sunday = monday.addDays(6);
    int n = 0;
    for (const Session& s : log.sessions)
        if (!s.deleted && s.kind == "prehab" && s.date >= monday && s.date <= sunday) ++n;
    return n;
}

} // namespace ironlog::prehab

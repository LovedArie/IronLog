#pragma once
// Programs.h — loads the goal programs from data/programs/*.json (F6).

#include <QString>
#include <vector>

#include "core/Program.h"

namespace ironlog {

class Programs {
public:
    // Loaded once from the Controller's data folder (":/data/programs").
    static const Programs& instance();
    // For tests: read from another folder.
    static Programs load(const QString& dataDir);

    const std::vector<Program>& all() const { return m_programs; }
    const Program* find(const std::string& id) const;
    // The user's program; falls back to "general", then to the first one.
    const Program& of(const Log& log) const;

private:
    std::vector<Program> m_programs;
};

} // namespace ironlog

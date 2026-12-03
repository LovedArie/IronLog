#pragma once
// Csv.h — the log as CSV text, one file per record type (F4, UI spec AC-5).
// ISO dates, the unit each record was logged in, empty cells for optional
// fields. Deleted records are left out.
//
// NEVER exported: progress photos (arc42 §8.14) and the notes on body
// limitations (they stay on the device, arc42 §8.1).

#include <string>
#include <vector>

#include "core/Catalog.h"
#include "core/Records.h"

namespace ironlog::csv {

struct File {
    std::string name;    // "sets.csv"
    std::string text;    // header line + one line per record, "\n" line ends
    int rows = 0;        // records (the header not counted)
};

// One cell: quoted when it holds a comma, a quote or a line break.
std::string cell(const std::string& value);
// "18:04" from a minute of the day.
std::string timeOf(int minute);
// A number without trailing zeros: 25 → "25", 102.5 → "102.5".
std::string number(double value);

File sets(const Log& log, const Catalog& catalog);
File cardio(const Log& log);
File stretching(const Log& log);
File checkIns(const Log& log);
File pain(const Log& log, const Catalog& catalog);
File sessions(const Log& log);
File goalTests(const Log& log);

// Every file of the export, in a fixed order.
std::vector<File> exportAll(const Log& log, const Catalog& catalog);

} // namespace ironlog::csv

#pragma once
// Exporter.h — writes the CSV export (F4, UI spec AC-5): one zip,
// "ironlog-<date>.zip", with one CSV per record type. Photos are never in it.

#include <QByteArray>
#include <QDateTime>
#include <QString>

#include "core/Catalog.h"
#include "core/Records.h"

namespace ironlog {

// The zip as bytes (also used by tests).
QByteArray csvZip(const Log& log, const Catalog& catalog, const QDateTime& stamp);

// Writes the zip into `folder` (atomically). Returns the file's path, or ""
// and fills `error`.
QString exportCsvZip(const Log& log, const Catalog& catalog, const QString& folder, Date today,
                     QString* error = nullptr);

} // namespace ironlog

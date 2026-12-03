#pragma once
// LogJson.h — the log and the catalog as JSON (schema v2, arc42 §8.2).
// Strict about the FILE (must be JSON with a known schemaVersion),
// tolerant about ITEMS (a bad record is skipped and counted).

#include <QByteArray>
#include <QJsonObject>
#include <QString>

#include "core/Catalog.h"
#include "core/Records.h"

namespace ironlog {

constexpr int kSchemaVersion = 2;

inline QString toQt(const std::string& s) { return QString::fromStdString(s); }
inline std::string toStd(const QString& s) { return s.toStdString(); }

QByteArray logToJson(const Log& log);

struct ParseResult {
    enum class Status { Ok, Unreadable };
    Status status = Status::Unreadable;
    Log log;
    int skippedItems = 0;
    bool migratedFromV1 = false;
    QString error;
};
// `catalog` is used by the v1 → v2 migration to turn exercise names into ids.
ParseResult logFromJson(const QByteArray& bytes, const Catalog& catalog);

// Reads data/exercises.json and data/stretches.json (and the picture index
// assets/exercises/exercises.json, if given) into a Catalog.
// `dataDir` is ":/data" in the app; tests may point at the source folder.
bool loadCatalog(Catalog& out, const QString& dataDir, const QString& pictureIndexPath = {},
                 QString* error = nullptr);

} // namespace ironlog

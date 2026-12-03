#include "services/Exporter.h"

#include <QDir>
#include <QSaveFile>

#include "core/Csv.h"
#include "services/ZipWriter.h"

namespace ironlog {

QByteArray csvZip(const Log& log, const Catalog& catalog, const QDateTime& stamp) {
    ZipWriter zip(stamp);
    for (const csv::File& f : csv::exportAll(log, catalog))
        zip.add(QString::fromStdString(f.name), QByteArray::fromStdString(f.text));
    return zip.finish();
}

QString exportCsvZip(const Log& log, const Catalog& catalog, const QString& folder, Date today, QString* error) {
    if (folder.isEmpty() || !QDir().mkpath(folder)) {
        if (error) *error = QStringLiteral("Can't use the folder \"%1\".").arg(folder);
        return {};
    }
    const QString path = QDir(folder).filePath(QStringLiteral("ironlog-%1.zip").arg(QString::fromStdString(today.toIso())));
    const QByteArray bytes = csvZip(log, catalog, QDateTime::currentDateTime());
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
        if (error) *error = file.errorString();
        return {};
    }
    return path;
}

} // namespace ironlog

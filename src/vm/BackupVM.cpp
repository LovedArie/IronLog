#include "vm/BackupVM.h"

#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStandardPaths>

#include "core/Csv.h"
#include "services/Exporter.h"
#include "services/LogJson.h"
#include "services/Persist.h"
#include "vm/LogText.h"

using namespace ironlog;

namespace {

QString sizeText(qint64 bytes) {
    if (bytes < 1024) return QStringLiteral("%1 B").arg(bytes);
    if (bytes < 1024 * 1024) return QStringLiteral("%1 KB").arg(qRound(bytes / 1024.0));
    return QStringLiteral("%1 MB").arg(text::num(bytes / (1024.0 * 1024.0)));
}

} // namespace

BackupVM::BackupVM(QObject* parent) : QObject(parent), m_c(Controller::instance()) { Q_ASSERT(m_c); }
BackupVM* BackupVM::create(QQmlEngine*, QJSEngine*) { return new BackupVM; }

QVariantList BackupVM::backups() const {
    const Date today = m_c->today();
    QVariantList out;
    for (const Store::Backup& b : m_c->store().backups()) {
        QString label = dayLabel(b.date);
        if (b.date == today) label += QStringLiteral(" · today");
        else if (b.date == today.addDays(-1)) label += QStringLiteral(" · yesterday");
        out << QVariantMap{{"path", b.path}, {"iso", isoOf(b.date)}, {"label", label}, {"day", dayLabel(b.date)},
                           {"size", sizeText(b.bytes)}};
    }
    return out;
}

QString BackupVM::backupFolder() const { return QDir::toNativeSeparators(m_c->store().backupDir()); }

bool BackupVM::backupNow() {
    Store& store = m_c->store();
    if (!store.save(m_c->log())) return false;          // the file on disk = the log right now
    // The daily backup is made once a day; "now" replaces today's copy.
    const Date today = m_c->today();
    for (const Store::Backup& b : store.backups())
        if (b.date == today) QFile::remove(b.path);
    const bool ok = store.backupDaily(today);
    persist::flush();
    emit backupsChanged();
    return ok;
}

QVariantMap BackupVM::restore(const QString& path) {
    QString label;
    for (const Store::Backup& b : m_c->store().backups())
        if (b.path == path) label = dayLabel(b.date);
    // Only files from the backup list: never an arbitrary path from the UI.
    if (label.isEmpty()) return {{"ok", false}, {"error", QStringLiteral("That backup is gone.")}};
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return {{"ok", false}, {"error", file.errorString()}};
    ParseResult parsed = logFromJson(file.readAll(), m_c->catalog());
    if (parsed.status != ParseResult::Status::Ok)
        return {{"ok", false}, {"error", QStringLiteral("That backup can't be read. Your log was not changed.")}};
    m_c->replaceLog(QStringLiteral("Restore backup"), std::move(parsed.log));
    return {{"ok", true}, {"label", label}};
}

QVariantList BackupVM::exportContents() const {
    QVariantList out;
    for (const csv::File& f : csv::exportAll(m_c->log(), m_c->catalog()))
        out << QVariantMap{{"name", toQt(f.name)}, {"rows", f.rows}};
    return out;
}

QString BackupVM::exportPreview(const QString& name, int lines) const {
    for (const csv::File& f : csv::exportAll(m_c->log(), m_c->catalog()))
        if (toQt(f.name) == name) return toQt(f.text).split('\n', Qt::SkipEmptyParts).mid(0, lines).join('\n');
    return {};
}

QUrl BackupVM::defaultExportFolder() const {
    return QUrl::fromLocalFile(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation));
}

QString BackupVM::exportFileName() const { return QStringLiteral("ironlog-%1.zip").arg(isoOf(m_c->today())); }

QVariantMap BackupVM::exportCsv(const QUrl& folder) {
    QString dir = folder.isLocalFile() ? folder.toLocalFile() : folder.toString();
    if (dir.isEmpty()) dir = defaultExportFolder().toLocalFile();
    QString error;
    const QString path = exportCsvZip(m_c->log(), m_c->catalog(), dir, m_c->today(), &error);
    if (path.isEmpty()) return {{"ok", false}, {"error", error}};
    return {{"ok", true}, {"path", QDir::toNativeSeparators(path)}};
}

void BackupVM::showInFolder(const QString& path) const {
    QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).isDir() ? path : QFileInfo(path).absolutePath()));
}

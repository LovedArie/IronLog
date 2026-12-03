#include "vm/PhotoVM.h"

#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <QImageReader>
#include <QSet>
#include <QStandardPaths>
#include <algorithm>
#include <map>

#include "services/Persist.h"
#include "vm/LogText.h"

using namespace ironlog;

namespace {

constexpr int kFullSide = 1600;      // longest side of the kept picture
constexpr int kPreviewSide = 360;
constexpr int kJpegQuality = 88;

bool knownPose(const QString& pose) { return pose == "front" || pose == "side" || pose == "back"; }

std::vector<const ProgressPhoto*> livePhotos(const Log& log) {
    std::vector<const ProgressPhoto*> out;
    for (const ProgressPhoto& p : log.photos)
        if (!p.deleted) out.push_back(&p);
    std::stable_sort(out.begin(), out.end(), [](const ProgressPhoto* a, const ProgressPhoto* b) { return a->date < b->date; });
    return out;
}

QString agoText(long days) {
    if (days <= 0) return QStringLiteral("today");
    if (days == 1) return QStringLiteral("yesterday");
    if (days < 7) return QStringLiteral("%1 days ago").arg(days);
    const long weeks = days / 7;
    return QStringLiteral("%1 %2 ago").arg(weeks).arg(weeks == 1 ? "week" : "weeks");
}

} // namespace

PhotoVM::PhotoVM(QObject* parent) : QObject(parent), m_c(Controller::instance()) {
    Q_ASSERT(m_c);
    removeUnusedFiles();
}
PhotoVM* PhotoVM::create(QQmlEngine*, QJSEngine*) { return new PhotoVM; }

QString PhotoVM::folder() const { return QFileInfo(m_c->store().path()).absolutePath() + "/photos"; }
QStringList PhotoVM::poses() const { return {"front", "side", "back"}; }
QUrl PhotoVM::picturesFolder() const {
    return QUrl::fromLocalFile(QStandardPaths::writableLocation(QStandardPaths::PicturesLocation));
}

// A deleted photo keeps its files while the app runs (so Undo works); they
// are removed here, at the next start, when nothing can bring it back.
void PhotoVM::removeUnusedFiles() const {
    const QDir dir(folder());
    if (!dir.exists()) return;
    // Only files a deleted record names: a file the log doesn't know is left
    // alone (the log may have failed to load, or be an older backup).
    QSet<QString> used, dropped;
    for (const ProgressPhoto& p : m_c->log().photos) {
        QSet<QString>& into = p.deleted ? dropped : used;
        into.insert(QFileInfo(toQt(p.fileRef)).fileName());
        into.insert(QFileInfo(toQt(p.previewRef)).fileName());
    }
    for (const QString& name : dropped)
        if (!name.isEmpty() && !used.contains(name)) QFile::remove(dir.filePath(name));
    if (!dropped.isEmpty()) persist::flush();
}

QVariantMap PhotoVM::photoMap(const ProgressPhoto* p) const {
    if (!p) return {{"id", QString()}};
    const QDir dir(folder());
    // Only plain file names are trusted: a synced or hand-edited log must not point outside the folder.
    auto url = [&](const std::string& ref) {
        const QString name = QFileInfo(toQt(ref)).fileName();
        return name.isEmpty() || !dir.exists(name) ? QUrl() : QUrl::fromLocalFile(dir.filePath(name));
    };
    const QUrl full = url(p->fileRef);
    const QUrl preview = url(p->previewRef);
    return {{"id", toQt(p->id)}, {"url", full}, {"preview", preview.isEmpty() ? full : preview},
            {"pose", toQt(p->pose)}, {"iso", isoOf(p->date)}, {"label", dayMonthLabel(p->date)},
            {"missing", full.isEmpty()}};
}

QVariantList PhotoVM::days() const {
    const auto photos = livePhotos(m_c->log());
    if (photos.empty()) return {};
    const Date first = photos.front()->date;
    std::map<long, QVariantMap, std::greater<long>> byDay;   // newest first
    for (const ProgressPhoto* p : photos) {
        QVariantMap& day = byDay[p->date.toDayNumber()];
        if (day.isEmpty()) {
            const long week = (p->date.toDayNumber() - first.toDayNumber()) / 7 + 1;
            day = {{"iso", isoOf(p->date)}, {"label", dayMonthLabel(p->date)}, {"week", QStringLiteral("Week %1").arg(week)},
                   {"count", 0}, {"front", photoMap(nullptr)}, {"side", photoMap(nullptr)}, {"back", photoMap(nullptr)}};
        }
        const QString pose = toQt(p->pose);
        if (!knownPose(pose)) continue;
        day[pose] = photoMap(p);
        day["count"] = day["count"].toInt() + 1;
    }
    QVariantList out;
    for (const auto& [number, day] : byDay) out << day;
    return out;
}

int PhotoVM::count() const { return static_cast<int>(livePhotos(m_c->log()).size()); }

QString PhotoVM::summary() const {
    const auto photos = livePhotos(m_c->log());
    if (photos.empty()) return QStringLiteral("none yet");
    return QStringLiteral("last: ") + agoText(m_c->today().toDayNumber() - photos.back()->date.toDayNumber());
}

QVariantMap PhotoVM::latest(const QString& pose, const QString& beforeIso) const {
    const Date before = dateOf(beforeIso, Date{9999, 1, 1});
    const ProgressPhoto* found = nullptr;
    for (const ProgressPhoto* p : livePhotos(m_c->log()))
        if (toQt(p->pose) == pose && p->date < before) found = p;
    return photoMap(found);
}

QVariantMap PhotoVM::compare(const QString& isoA, const QString& isoB, const QString& pose) const {
    const Log& log = m_c->log();
    const Unit user = bodyUnit(log.profile);
    auto side = [&](const QString& iso) {
        const Date day = dateOf(iso);
        const ProgressPhoto* photo = nullptr;
        for (const ProgressPhoto* p : livePhotos(log))
            if (p->date == day && toQt(p->pose) == pose) photo = p;
        QVariantMap out = photoMap(photo);
        out["label"] = dayMonthLabel(day);
        // The check-in closest to that day, within a week.
        const BodyCheckIn* near = nullptr;
        for (const BodyCheckIn& c : log.checkIns) {
            if (c.deleted) continue;
            const long gap = std::labs(c.date.toDayNumber() - day.toDayNumber());
            if (gap <= 7 && (!near || gap < std::labs(near->date.toDayNumber() - day.toDayNumber()))) near = &c;
        }
        out["weight"] = near ? text::weight(near->bodyweight, near->unit, user) : QStringLiteral("–");
        out["waist"] = near && near->waistCm > 0 ? QStringLiteral("%1 cm").arg(text::num(near->waistCm)) : QStringLiteral("–");
        return out;
    };
    return {{"a", side(isoA)}, {"b", side(isoB)}};
}

QVariantMap PhotoVM::importPhoto(const QUrl& file, const QString& pose, const QString& iso) {
    auto fail = [](const QString& why) { return QVariantMap{{"ok", false}, {"error", why}}; };
    if (!knownPose(pose)) return fail(QStringLiteral("Pick front, side or back."));
    const QString source = file.isLocalFile() ? file.toLocalFile() : file.toString();
    QImageReader reader(source);
    reader.setAutoTransform(true);   // phone pictures carry their rotation in the file
    const QImage image = reader.read();
    if (image.isNull()) return fail(QStringLiteral("That file isn't a picture the app can read."));

    if (!QDir().mkpath(folder())) return fail(QStringLiteral("Can't make the photos folder."));
    const QDir dir(folder());
    const Date day = dateOf(iso, m_c->today());
    ProgressPhoto photo;
    photo.date = day;
    photo.pose = pose.toStdString();
    photo = m_c->stamped(photo);
    const QString base = isoOf(day) + "-" + pose + "-" + toQt(photo.id).right(8);
    photo.fileRef = (base + ".jpg").toStdString();
    photo.previewRef = (base + ".preview.jpg").toStdString();
    // Saving again drops whatever the camera wrote into the file (place, device, time).
    const QImage full = image.width() > kFullSide || image.height() > kFullSide
                            ? image.scaled(kFullSide, kFullSide, Qt::KeepAspectRatio, Qt::SmoothTransformation) : image;
    const QImage preview = image.scaled(kPreviewSide, kPreviewSide, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    if (!full.save(dir.filePath(toQt(photo.fileRef)), "JPG", kJpegQuality) ||
        !preview.save(dir.filePath(toQt(photo.previewRef)), "JPG", kJpegQuality)) {
        QFile::remove(dir.filePath(toQt(photo.fileRef)));
        QFile::remove(dir.filePath(toQt(photo.previewRef)));
        return fail(QStringLiteral("Can't save the picture."));
    }
    persist::flush();   // web: the two picture files (Persist.h)
    for (const BodyCheckIn& c : m_c->log().checkIns)
        if (!c.deleted && c.date == day) photo.checkInId = c.id;

    const qint64 now = m_c->nowMs();
    m_c->change(QStringLiteral("Add photo"), [&](Log& log) {
        for (ProgressPhoto& old : log.photos)
            if (!old.deleted && old.date == day && old.pose == photo.pose) { old.deleted = true; old.updatedAt = now; }
        log.photos.push_back(photo);
    });
    return {{"ok", true}, {"id", toQt(photo.id)}};
}

bool PhotoVM::deletePhoto(const QString& id) {
    const ProgressPhoto* p = findById(m_c->log().photos, id.toStdString());
    if (!p || p->deleted) return false;
    const qint64 now = m_c->nowMs();
    m_c->change(QStringLiteral("Delete photo"), [&](Log& log) {
        if (ProgressPhoto* target = findById(log.photos, id.toStdString())) { target->deleted = true; target->updatedAt = now; }
    });
    return true;
}

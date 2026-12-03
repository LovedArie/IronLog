#pragma once
// PhotoVM — progress photos (UI spec PR-4…7, F21). QML singleton.
//
// On the desktop a photo is IMPORTED from a file (there is no camera module).
// The app keeps its own copy — a scaled picture and a small preview — in the
// folder "photos" beside the log file. Photos stay on this device: they are
// never in the CSV export, and nothing here encrypts or uploads them.

#include <QObject>
#include <QQmlEngine>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>

#include "services/Controller.h"

class PhotoVM : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // True while a file dialog is open: the Photos screen then doesn't treat
    // the app losing focus as "went to the background".
    Q_PROPERTY(bool picking MEMBER m_picking NOTIFY pickingChanged)
public:
    explicit PhotoVM(QObject* parent = nullptr);
    static PhotoVM* create(QQmlEngine*, QJSEngine*);

    Q_INVOKABLE QString folder() const;                 // where the copies live
    Q_INVOKABLE QStringList poses() const;              // front, side, back
    // Newest first: [{iso, label "Sun 22 Nov", week "Week 7", count,
    //                 front: {id, url, preview} | {id: ""}, side: {…}, back: {…}}]
    Q_INVOKABLE QVariantList days() const;
    Q_INVOKABLE int count() const;
    Q_INVOKABLE QString summary() const;                // "last: 1 week ago" | "none yet"
    // The newest photo of a pose before `beforeIso` ("" = any day): {id, url, preview, iso, label} | {id: ""}
    Q_INVOKABLE QVariantMap latest(const QString& pose, const QString& beforeIso = {}) const;
    // Both sides of a comparison:
    // {a: {id, url, label, weight, waist}, b: {…}} — weight and waist from the nearest check-in.
    Q_INVOKABLE QVariantMap compare(const QString& isoA, const QString& isoB, const QString& pose) const;

    // Copies the picture in. One photo per day and pose: a new one replaces the old.
    // {ok, id, error}
    Q_INVOKABLE QVariantMap importPhoto(const QUrl& file, const QString& pose, const QString& iso);
    Q_INVOKABLE bool deletePhoto(const QString& id);    // undoable; the files go at the next start
    Q_INVOKABLE QUrl picturesFolder() const;            // where the file dialog starts

signals:
    void pickingChanged();

private:
    bool m_picking = false;
    QVariantMap photoMap(const ironlog::ProgressPhoto* p) const;
    void removeUnusedFiles() const;   // files of photos deleted in an earlier run
    ironlog::Controller* m_c;
};

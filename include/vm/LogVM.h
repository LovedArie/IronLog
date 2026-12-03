#pragma once
// LogVM — the Log tab (UI spec LG-1…3): what happened each day, edit a set,
// delete with Undo, add something by hand for any day. QML singleton.
//
// Weights going in and out of QML are in the USER's unit (App.units); the
// record keeps the unit it was entered in (arc42 §8.7).

#include <QObject>
#include <QQmlEngine>
#include <QVariantList>
#include <QVariantMap>

#include "services/Controller.h"

class LogVM : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
public:
    explicit LogVM(QObject* parent = nullptr);
    static LogVM* create(QQmlEngine*, QJSEngine*);

    // The day strip: the last `count` days, today last.
    // [{iso, weekday "Sun", day 22, label "Sun 22", entries 2, today}]
    Q_INVOKABLE QVariantList days(int count = 28) const;
    // One row per entry of a day, in time order:
    // [{type: session|sets|cardio|stretch|checkin, id, title, meta, time "18:00"}]
    Q_INVOKABLE QVariantList entries(const QString& iso) const;
    // "Exams" when a pause covers the day, else "".
    Q_INVOKABLE QString pauseOn(const QString& iso) const;

    // Everything the entry sheet shows:
    // {type, id, iso, title, meta, found, sets: [{id, exerciseId, name, text, pr, type, note}],
    //  lines: ["35 min", "4.5 km/h · 5 %"]}
    Q_INVOKABLE QVariantMap entry(const QString& type, const QString& id, const QString& iso) const;
    // One set for the editor: {id, exerciseId, name, timed, weight, reps, seconds, rir, type, note, step}
    Q_INVOKABLE QVariantMap setInfo(const QString& id) const;
    // Pre-fill for a new set of an exercise: {timed, weight, reps, seconds, step, lastText}
    Q_INVOKABLE QVariantMap lastSet(const QString& exerciseId) const;

    // ---- changes (all undoable) ----
    // fields: weight, reps, seconds, rir (-1 = none), type, note
    Q_INVOKABLE bool updateSet(const QString& id, const QVariantMap& fields);
    Q_INVOKABLE bool deleteSet(const QString& id);
    // Deletes the entry and everything that belongs to it (a session's sets and cardio).
    Q_INVOKABLE bool deleteEntry(const QString& type, const QString& id, const QString& iso);
    // `count` equal sets, added to that day's last strength session (or a new one).
    Q_INVOKABLE bool addSets(const QString& iso, const QString& exerciseId, double weight, int reps, int seconds, int count);
    // speed in the user's unit (mph for lb users, km/h for kg); 0 = not given.
    Q_INVOKABLE bool addCardio(const QString& iso, int minutes, double speed, double incline, const QString& feel);
    Q_INVOKABLE bool addSport(const QString& iso, const QString& sportName, int minutes, const QString& intensity);
    Q_INVOKABLE bool addStretch(const QString& iso, const QString& routineId, int minutes);

    // For the forms.
    Q_INVOKABLE QString sportName() const;          // the profile's sport, or "Badminton"
    Q_INVOKABLE QVariantList routines() const;      // [{id, title}] + the cool-down
    Q_INVOKABLE QString speedUnit() const;          // "mph" | "km/h"

private:
    ironlog::Controller* m_c;
};

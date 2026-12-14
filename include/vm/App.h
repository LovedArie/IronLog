#pragma once
// App — the view model every screen shares. QML singleton.
//
// HOW QML STAYS IN SYNC: every change goes through the Controller, which
// emits logChanged(); App then bumps `rev`. A binding that reads the log
// mentions App.rev so it re-runs:
//
//     property var plan: { App.watch(App.rev); return PlanVM.current() }
//
// watch() does nothing; it only makes the binding USE the value. A bare
// `App.rev;` statement is dropped by the QML compiler, and the binding then
// never re-runs (see TROUBLESHOOTING).
//
// View models return plain data (QVariantMap / QVariantList) — screens only
// display it, and call Q_INVOKABLE actions to change things.

#include <QObject>
#include <QQmlEngine>
#include <QUrl>
#include <QVariantMap>

#include "services/Controller.h"

class App : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(int rev READ rev NOTIFY revChanged)
    Q_PROPERTY(QString today READ today NOTIFY revChanged)            // ISO "2026-11-23"
    Q_PROPERTY(QString todayLabel READ todayLabel NOTIFY revChanged)  // "Mon 23 Nov"
    Q_PROPERTY(bool gameOn READ gameOn WRITE setGameOn NOTIFY revChanged)
    Q_PROPERTY(QString units READ units WRITE setUnits NOTIFY revChanged)   // lb | kg: training weights
    Q_PROPERTY(QString bodyUnits READ bodyUnits WRITE setBodyUnits NOTIFY revChanged)   // lb | kg: the scale
    Q_PROPERTY(bool onboarded READ onboarded NOTIFY revChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY undoChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY undoChanged)
    Q_PROPERTY(QString undoText READ undoText NOTIFY undoChanged)
    Q_PROPERTY(QString version READ version CONSTANT)
    Q_PROPERTY(QString dataPath READ dataPath CONSTANT)
    Q_PROPERTY(QString notice READ notice CONSTANT)                   // message from loading, "" = none
    Q_PROPERTY(bool hasMultimedia READ hasMultimedia CONSTANT)
public:
    explicit App(QObject* parent = nullptr);
    static App* create(QQmlEngine*, QJSEngine*);

    int rev() const { return m_rev; }
    QString today() const;
    QString todayLabel() const;
    bool gameOn() const;
    void setGameOn(bool on);
    QString units() const;
    void setUnits(const QString& u);
    QString bodyUnits() const;
    void setBodyUnits(const QString& u);
    bool onboarded() const;
    bool canUndo() const;
    bool canRedo() const;
    QString undoText() const;
    QString version() const;
    QString dataPath() const;
    QString notice() const;
    bool hasMultimedia() const;

    Q_INVOKABLE void watch(const QVariant&) const {}   // see the note at the top
    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();

    // ---- formatting (the user's unit; weights are stored as entered) ----
    // fmtWeight(20, "lb") → "20 lb" or "9 kg"; 0 → "body".
    Q_INVOKABLE QString fmtWeight(double weight, const QString& unit = QStringLiteral("lb")) const;
    // The number only, in the user's unit, rounded to the plate step.
    Q_INVOKABLE double inUserUnit(double weight, const QString& unit = QStringLiteral("lb")) const;
    Q_INVOKABLE QString fmtSpeed(double kmh) const;                 // "2.8 mph" or "4.5 km/h"
    Q_INVOKABLE QString fmtTime(int seconds) const;                 // "1:30"
    Q_INVOKABLE QString dayLabel(const QString& iso) const;         // "Sun 22"
    Q_INVOKABLE QString dayMonthLabel(const QString& iso) const;    // "Sun 22 Nov"
    Q_INVOKABLE QString addDays(const QString& iso, int n) const;
    Q_INVOKABLE int daysBetween(const QString& fromIso, const QString& toIso) const;

    // ---- catalog ----
    // {id, name, kind, pattern, skill, compound, sets, repsLow, repsHigh, seconds,
    //  main:[names], helpers:[names], cues:[..], form:[{part, text, avoid, x, y, xWoman, yWoman}], feel:[..], notFeel:[{what, fix}], why, kneeling,
    //  hasPicture, hasDiagram}
    Q_INVOKABLE QVariantMap exercise(const QString& id) const;
    Q_INVOKABLE QString exerciseName(const QString& id) const;
    Q_INVOKABLE QVariantList exercises() const;                     // [{id, name, skill, kind}] sorted by name
    Q_INVOKABLE QStringList joints() const;                         // "Knee", "Shoulder"…
    Q_INVOKABLE QStringList skills() const;

    // ---- pictures (ADR-025, ADR-032): "" when the file doesn't exist ----
    Q_INVOKABLE QUrl howUrl(const QString& exerciseId) const;       // follows Prefs.picChar
    // A further picture of the exercise: view "form" (front view: stance, feet,
    // back) or "avoid" (the usual mistake next to the right way).
    Q_INVOKABLE QUrl extraUrl(const QString& exerciseId, const QString& view) const;
    Q_INVOKABLE QUrl muscleUrl(const QString& exerciseId) const;
    Q_INVOKABLE QUrl clipUrl(const QString& exerciseId) const;
    Q_INVOKABLE QUrl stretchUrl(const QString& pictureKey) const;
    Q_INVOKABLE QUrl assetUrl(const QString& relativePath) const;   // "game/ironlog-bodymap-key.png"
    Q_INVOKABLE QString readText(const QString& resourcePath) const; // ":/assets/game/bodymap-paths.json"

    // ---- small synced key/value state (Profile::kv) ----
    Q_INVOKABLE QString kv(const QString& key, const QString& fallback = {}) const;
    Q_INVOKABLE void setKv(const QString& key, const QString& value);

    // ---- device ----
    Q_INVOKABLE void beep();                  // rest over, switch sides (if Prefs.sounds)
    Q_INVOKABLE void haptic(int kind = 0);    // no-op on desktop
    Q_INVOKABLE void keepScreenOn(bool on);   // no-op on desktop
    Q_INVOKABLE qint64 nowMs() const;         // for timers that store end times (G10)
    Q_INVOKABLE void loadDemo();              // replace the log with sample data (undoable)

signals:
    void revChanged();
    void undoChanged();

private:
    QString picture(const QString& file) const;
    ironlog::Controller* m_c;
    int m_rev = 0;
};

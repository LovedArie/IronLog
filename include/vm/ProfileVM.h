#pragma once
// ProfileVM — the first run (ON-1…10), Settings (SE-1) and equipment (SE-2).
// QML singleton.
//
// First run: the answers live in a DRAFT here. Next, Back and Skip only
// change the draft; applyDraft() writes everything in ONE controller change
// (profile, limitations, game mode, return ramp), so a half-finished set-up
// never leaves half a profile behind.

#include <QObject>
#include <QQmlEngine>
#include <QVariantList>
#include <QVariantMap>

#include "services/Controller.h"

class ProfileVM : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // {goal, units, bodyUnits: "" (same) | lb | kg, days:[0..6], place: home|gym|both, dumbbells:[lb], other:[..],
    //  care: no|yes, joints:[{joint, side, stage}], sport: id or "", sportDays:[0..6],
    //  start: "" | month | 1-3 | 3-12 | year, game: "" | on | off}
    Q_PROPERTY(QVariantMap draft READ draft NOTIFY draftChanged)
public:
    explicit ProfileVM(QObject* parent = nullptr);
    static ProfileVM* create(QQmlEngine*, QJSEngine*);

    QVariantMap draft() const { return m_draft; }

    // ---- first run ----
    // replay = false: safe defaults only (no guessed goal, start or game).
    // replay = true: start from the answers the profile already holds.
    Q_INVOKABLE void beginDraft(bool replay);
    Q_INVOKABLE void setDraft(const QString& key, const QVariant& value);
    Q_INVOKABLE void toggleDraft(const QString& listKey, const QVariant& value);   // days, sportDays, dumbbells, other
    Q_INVOKABLE void toggleJoint(const QString& joint);                            // adds at Both, stage 1
    Q_INVOKABLE void setJoint(int index, const QString& key, const QVariant& value);   // key: side | stage
    // step: goal | days | places | body | sport | start | game
    Q_INVOKABLE bool stepOk(const QString& step) const;
    Q_INVOKABLE void skip(const QString& step);        // body → No · sport → None
    Q_INVOKABLE QVariantList summary() const;          // [{step, label, value}]
    Q_INVOKABLE QStringList notes() const;             // sport-day clash, morning stretch
    Q_INVOKABLE void applyDraft();

    // ---- words and choices ----
    Q_INVOKABLE QVariantList goals() const;            // [{id, name, blurb, strength, cardio}]
    Q_INVOKABLE QVariantList sports() const;           // [{id, name}], "" = None
    Q_INVOKABLE QVariantList startChoices() const;     // [{id, title, subtitle}]
    Q_INVOKABLE QStringList weekdays() const;          // Mon … Sun
    Q_INVOKABLE QVariantList dumbbellChoices() const;  // 5 … 50 lb
    Q_INVOKABLE double dumbbellLb(double weight, const QString& unit) const;   // typed weight → lb (0 = not usable)
    Q_INVOKABLE QStringList otherItems() const;        // Bands, Mat, …
    Q_INVOKABLE QString feelText(const QString& joint, int stage) const;   // "Squats to a box feel OK; lunges don't"
    Q_INVOKABLE QString stageUse(const QString& joint, int stage) const;   // "Plans use: …"
    Q_INVOKABLE QString sportName(const QString& id) const;
    Q_INVOKABLE QString daysText(const QVariantList& days) const;          // "Mon Wed Fri"
    Q_INVOKABLE QString parqUrl() const;

    // ---- settings (each call is one small change) ----
    // {goal, goalName, days, daysText, sport, sportText, limitsText, lastTrained,
    //  smallSpace, quietOnly, restSeconds, home, gym, limited (kit summaries)}
    Q_INVOKABLE QVariantMap profile() const;
    Q_INVOKABLE void setGoal(const QString& programId);
    Q_INVOKABLE void setDays(const QVariantList& days);
    Q_INVOKABLE void setRestSeconds(int seconds);      // kv "rest.seconds", default 90
    Q_INVOKABLE QVariantMap kit(const QString& place) const;               // {dumbbells:[lb], other:[..]}
    Q_INVOKABLE QString kitText(const QString& place) const;               // "DB 5–25 lb, Bands, Mat"
    Q_INVOKABLE void toggleDumbbell(const QString& place, double lb);
    Q_INVOKABLE bool addDumbbell(const QString& place, double lb);         // false = already there
    Q_INVOKABLE void toggleOther(const QString& place, const QString& item);
    Q_INVOKABLE void setSmallSpace(bool on);
    Q_INVOKABLE void setQuietOnly(bool on);

signals:
    void draftChanged();

private:
    QString kitSummary(const QVariantList& dumbbells, const QStringList& other, const QString& unit) const;
    void editProfile(const std::function<void(ironlog::Profile&)>& edit);
    ironlog::Controller* m_c;
    QVariantMap m_draft;
};

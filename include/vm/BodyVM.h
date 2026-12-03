#pragma once
// BodyVM — body limitations and pain reports (F25, ADR-026). QML singleton.
//
// The records are Limitation and PainReport; everything shown here (stage in
// force, red flags, holds, the morning question) is derived by core/Body.h.
// Pain is recorded and acted on — never praised, never worth XP.

#include <QObject>
#include <QQmlEngine>
#include <QVariantList>
#include <QVariantMap>

#include "core/Body.h"
#include "services/Controller.h"

class BodyVM : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
public:
    explicit BodyVM(QObject* parent = nullptr);
    static BodyVM* create(QQmlEngine*, QJSEngine*);

    // ---- limitations (YU-7) ----
    // [{joint, side, sideIndex (0 left · 1 right · 2 both), stage (set by the user),
    //   stageNow (in force today), ladder, unlocks, lowered, loweredText, hold, redFlag}]
    Q_INVOKABLE QVariantList limitations() const;
    Q_INVOKABLE QStringList redFlags() const;                 // joints out until cleared
    Q_INVOKABLE QStringList freeJoints() const;               // joints with no limitation yet
    Q_INVOKABLE QString ladderText(const QString& joint, int stage) const;
    Q_INVOKABLE QString summary() const;                      // "Knee (right) · stage 2" or ""
    // {limited, side, stage, baseStage, redFlag, hold, lowered}
    Q_INVOKABLE QVariantMap state(const QString& joint) const;

    Q_INVOKABLE void add(const QString& joint);               // starts at stage 1, both sides
    Q_INVOKABLE void setStage(const QString& joint, int stage);
    Q_INVOKABLE void setSide(const QString& joint, const QString& side);
    Q_INVOKABLE void remove(const QString& joint);            // undoable (App.undo)
    Q_INVOKABLE void clearRedFlag(const QString& joint);      // "cleared by a professional"

    // ---- pain (SS-6, YU-8) ----
    Q_INVOKABLE QStringList flags() const;                    // the red-flag questions
    // The joint an exercise loads most ("" if none): pre-picks "Where?".
    Q_INVOKABLE QString jointOf(const QString& exerciseId) const;
    // What the card says before saving: {text, warn}. level < 0 = not picked.
    Q_INVOKABLE QVariantMap painVerdict(int level, bool flagged) const;
    Q_INVOKABLE QVariantMap flareVerdict(const QString& joint, int level, bool flagged) const;
    // Pain during a session's exercise (exerciseId "" = not sure).
    Q_INVOKABLE void reportSessionPain(const QString& exerciseId, const QString& joint, int level,
                                       const QStringList& flags);
    // A flare-up at any time. Above 5 with no limitation → also adds one at stage 1.
    Q_INVOKABLE void reportFlare(const QString& joint, const QString& side, int level, const QStringList& flags);
    Q_INVOKABLE void rateWeek(const QString& joint, int level);
    // [{date, label, kind, level, exercise, flags}] oldest first
    Q_INVOKABLE QVariantList painLog(const QString& joint) const;
    // [{joint, side, level, flagged}] for the body map
    Q_INVOKABLE QVariantList pins() const;

    // ---- the next-morning question (TD-3) ----
    // {} when nothing is pending, else {joint, jointLower, level, title, text}
    Q_INVOKABLE QVariantMap pendingMorningCheck() const;
    // Saves the answer and says, in words, what happens now.
    Q_INVOKABLE QString answerMorning(int level);

private:
    void addLimitationIfNone(ironlog::Log& log, ironlog::Joint joint, ironlog::Side side) const;
    ironlog::Side sideFor(ironlog::Joint joint) const;
    ironlog::Controller* m_c;
};

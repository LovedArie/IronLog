#pragma once
// CardioVM — the cardio program, the talk test and the running walk
// (UI spec CP-3, CP-4; arc42 §8.20). QML singleton.
//
// The walk lives HERE, not in the screen: ⌄ minimise closes the screen and
// the walk keeps going (`active` stays true, the mini bar shows `miniText`).
// All times come from stored timestamps (G10): the 250 ms timer only
// redraws and beeps, so a locked phone never loses time.

#include <QObject>
#include <QQmlEngine>
#include <QStringList>
#include <QTimer>
#include <QVariantMap>

#include "core/Cardio.h"
#include "services/Controller.h"

class CardioVM : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool active READ active NOTIFY activeChanged)        // a walk is running, paused or waiting to be saved
    Q_PROPERTY(QString miniText READ miniText NOTIFY tickChanged)   // "Zone 2 walk · Main · 33:58 left"
    Q_PROPERTY(int tick READ tick NOTIFY tickChanged)               // bumps 4× a second while a clock runs
    Q_PROPERTY(bool talkActive READ talkActive NOTIFY activeChanged)
public:
    explicit CardioVM(QObject* parent = nullptr);
    static CardioVM* create(QQmlEngine*, QJSEngine*);

    bool active() const { return m_on; }
    bool talkActive() const { return m_talkOn; }
    int tick() const { return m_tick; }
    QString miniText() const;

    // ---- the program (CP-3) ----
    // {hasBase, week, heading, built, rows:[{weeks, minutes, speed, incline, change, current}],
    //  caption, next, intervals, jogging, walkTitle, walkMinutes, startText, weekLine, railTip, why:[…]}
    Q_INVOKABLE QVariantMap program() const;

    // ---- the walk (CP-4) ----
    Q_INVOKABLE void start();                   // today's walk; does nothing while one is active
    // {title, week, paused, finished, parts:[{label, now, done}], partName, leftMs, elapsedMs,
    //  interval:{on, fast, n, of, leftMs, title}, speedKmh, incline, coach, railTip,
    //  minutes, mainSpeedKmh, mainIncline, xp, askFeel, feel}
    Q_INVOKABLE QVariantMap state() const;
    Q_INVOKABLE void adjustSpeed(int direction);    // ±0.1 mph (or km/h), for this part only
    Q_INVOKABLE void adjustIncline(int direction);  // ±1 %
    Q_INVOKABLE void pause();
    Q_INVOKABLE void resume();
    Q_INVOKABLE void finish();                  // stop here → the done screen
    Q_INVOKABLE void setFeel(const QString& feel);  // easy | right | hard (weeks 1–2)
    Q_INVOKABLE QString save();                 // writes Session + CardioEntry; returns the snackbar text
    Q_INVOKABLE void discard();                 // forget the walk
    Q_INVOKABLE void skip(int seconds);         // developer aid: jump ahead (screenshots, tests by hand)

    // ---- the talk test (CP-3) ----
    // {first, speedKmh, incline, speedStep}: where the test starts.
    Q_INVOKABLE QVariantMap talkDefaults() const;
    Q_INVOKABLE void talkStart(double speedKmh, double incline);
    // {phase: idle|run|result, elapsedMs, totalMs, asking, question, of, nextAt, speedKmh, incline,
    //  answers:[{at, text}], week}
    Q_INVOKABLE QVariantMap talkState() const;
    Q_INVOKABLE void talkAnswer(const QString& answer);   // harder | right | hard
    Q_INVOKABLE QString talkSave();             // writes the pace; returns the snackbar text
    Q_INVOKABLE void talkStop();
    Q_INVOKABLE void talkSkip(int seconds);     // developer aid

signals:
    void activeChanged();
    void tickChanged();

private:
    void onTick();
    void bump();
    void beep() const;
    void syncTimer();
    qint64 elapsed() const;
    qint64 talkElapsed() const;
    ironlog::cardio::Where where() const;
    int doneMinutes() const;
    QString speedText(double kmh) const;
    QString title() const;

    ironlog::Controller* m_c = nullptr;
    QTimer m_timer;
    int m_tick = 0;

    // the walk
    bool m_on = false;
    ironlog::cardio::Walk m_walk;
    int m_week = 0;
    qint64 m_start = 0, m_pausedAt = 0, m_pausedMs = 0, m_skipMs = 0;
    qint64 m_doneAt = -1;                 // elapsed ms when it ended; -1 = still walking
    double m_adjSpeed[3] = {0, 0, 0};     // per part
    double m_adjIncline[3] = {0, 0, 0};
    QString m_feel = QStringLiteral("right");
    ironlog::cardio::Where m_last;        // to notice a change → beep

    // the talk test
    bool m_talkOn = false;
    qint64 m_talkStart = 0, m_talkSkip = 0;
    double m_talkSpeed = 0, m_talkIncline = 0;
    QStringList m_talkAnswers;
    bool m_talkAsked = false;             // to beep once per question
};

#pragma once
// SyncVM — the account and sync status for QML (UI spec AC-1 … AC-3).
// QML singleton: `SyncVM.signedIn`, `SyncVM.statusText`, `SyncVM.signIn(…)`.
//
// The work is in services/SyncClient; this class only turns it into words
// and properties. Account details live in Prefs (this device's settings).

#include <QObject>
#include <QQmlEngine>
#include <QVariantList>

#include "services/SyncClient.h"

class SyncVM : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool signedIn READ signedIn NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)                  // a join or sign-in is running
    Q_PROPERTY(QString state READ state NOTIFY changed)             // signedOut | synced | syncing | offline | error
    Q_PROPERTY(QString icon READ icon NOTIFY changed)               // ● ◌ ▲ ○ — never colour alone
    Q_PROPERTY(QString shortStatus READ shortStatus NOTIFY changed) // "● Synced" (Today's date line, Settings row)
    Q_PROPERTY(QString statusText READ statusText NOTIFY changed)   // "Synced · 2 min ago"
    Q_PROPERTY(QString username READ username NOTIFY changed)
    Q_PROPERTY(QString server READ server NOTIFY changed)           // without "https://"
    Q_PROPERTY(QString suggestedServer READ suggestedServer NOTIFY changed)
    Q_PROPERTY(QVariantList devices READ devices NOTIFY changed)
    Q_PROPERTY(int minPassword READ minPassword CONSTANT)
public:
    explicit SyncVM(QObject* parent = nullptr);
    static SyncVM* create(QQmlEngine*, QJSEngine*);

    bool signedIn() const { return m_client->signedIn(); }
    bool busy() const { return m_client->busy(); }
    QString state() const;
    QString icon() const;
    QString shortStatus() const;
    QString statusText() const;
    QString username() const { return m_client->username(); }
    QString server() const;
    QString suggestedServer() const;
    QVariantList devices() const;
    int minPassword() const;

    Q_INVOKABLE void signIn(const QString& server, const QString& username, const QString& password);
    Q_INVOKABLE void join(const QString& server, const QString& invite, const QString& username, const QString& password);
    Q_INVOKABLE void signOut();
    Q_INVOKABLE void syncNow();
    Q_INVOKABLE void refreshDevices();
    Q_INVOKABLE void revokeDevice(const QString& id);

    // "" = fine; else the hint to show under a NEW password ("12 of 15 characters", "▲ Too common…").
    Q_INVOKABLE QString passwordProblem(const QString& password) const;
    Q_INVOKABLE bool passwordTooCommon(const QString& password) const;
    // "" = fine; else what is wrong with a username.
    Q_INVOKABLE QString usernameProblem(const QString& username) const;
    // The words for an authDone code (UI spec AC-1 / AC-2 error tables).
    Q_INVOKABLE QString errorText(const QString& code) const;

signals:
    void changed();
    void authDone(const QString& code, int waitSeconds, bool joined);
    void synced(int fromOtherDevices, bool byHand);
    void signedOutByServer();

private:
    ironlog::SyncClient* m_client;
};

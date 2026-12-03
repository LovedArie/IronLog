#pragma once
// AccountVM — sign in, join, account & sync (UI spec AC-1, AC-2, AC-3; F15–F17).
// QML singleton over ironlog::SyncService, which does the real work.
//
// The words live HERE, not in QML, so every screen says the same thing:
// the Today date line, the Settings row and AC-3 all read shortStatus.

#include <QObject>
#include <QQmlEngine>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

#include "services/SyncService.h"

class AccountVM : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool available READ available CONSTANT)              // false: built without sync
    Q_PROPERTY(QString status READ status NOTIFY changed)           // signedOut | synced | syncing | offline | error
    Q_PROPERTY(bool signedIn READ signedIn NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)                  // signing in / joining
    Q_PROPERTY(QString user READ user NOTIFY changed)
    Q_PROPERTY(QString serverHost READ serverHost NOTIFY changed)   // "ironlog.example.com"
    Q_PROPERTY(QString serverUrl READ serverUrl NOTIFY changed)     // for the form: last used or built-in
    Q_PROPERTY(QString boundUser READ boundUser NOTIFY changed)     // whose log this device holds
    Q_PROPERTY(QString icon READ icon NOTIFY changed)               // ● ◌ ▲ ○
    Q_PROPERTY(QString tone READ tone NOTIFY changed)               // on | info | muted | danger
    Q_PROPERTY(QString shortStatus READ shortStatus NOTIFY changed) // "● Synced", "○ This phone only"
    Q_PROPERTY(QString statusText READ statusText NOTIFY changed)   // "Synced · 2 min ago"
    Q_PROPERTY(QString problem READ problem NOTIFY changed)
    Q_PROPERTY(QVariantList devices READ devices NOTIFY devicesChanged)
public:
    explicit AccountVM(QObject* parent = nullptr);
    static AccountVM* create(QQmlEngine*, QJSEngine*);

    bool available() const { return m_s != nullptr; }
    QString status() const;
    bool signedIn() const { return m_s && m_s->signedIn(); }
    bool busy() const { return m_s && m_s->busy(); }
    QString user() const { return m_s ? m_s->user() : QString(); }
    QString serverHost() const;
    QString serverUrl() const;
    QString boundUser() const { return m_s ? m_s->boundUser() : QString(); }
    QString icon() const;
    QString tone() const;
    QString shortStatus() const;
    QString statusText() const;
    QString problem() const { return m_s ? m_s->problem() : QString(); }
    QVariantList devices() const;

    Q_INVOKABLE void signIn(const QString& server, const QString& user, const QString& password);
    Q_INVOKABLE void join(const QString& server, const QString& invite, const QString& user, const QString& password);
    Q_INVOKABLE void signOut();
    Q_INVOKABLE void syncNow();
    Q_INVOKABLE void refreshDevices();
    Q_INVOKABLE void revokeDevice(const QString& id);

    // Live hints while typing (AC-2). {ok, text, bad}
    Q_INVOKABLE QVariantMap passwordHint(const QString& password, const QString& username);
    Q_INVOKABLE QVariantMap usernameHint(const QString& username) const;
    // The alert text for an accountDone code.
    Q_INVOKABLE QString errorText(const QString& code, int retryAfter = 0) const;

signals:
    void changed();
    void devicesChanged();
    void accountDone(const QString& code, int retryAfter, const QString& message);
    void synced(bool ok, const QString& note);

private:
    const QSet<QString>& leaked();
    ironlog::SyncService* m_s;
    QTimer m_tick;   // "2 min ago" keeps itself true
};

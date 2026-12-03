#pragma once
// SyncService — the POLICY of sync: when to sync, what to send, what to keep
// (arc42 §8.3, ADR-015, ADR-034). SyncClient below it only moves JSON.
//
// ONE RULE MAKES IT SAFE: the server's copy is always MERGED in, never
// adopted. TickTimer's "pull" REPLACED the planner, so a new, empty server
// looked like "the server moved, take its version" and emptied the device
// (TickTimer ROLLOUT §2f). Here a pull is sync::merge(local, remote): an
// empty server changes nothing locally, and everything is uploaded.
//
// One sync, step by step:
//
//   1. a session token          POST /session {deviceToken}       (once per run)
//   2. what the server has      GET /log  (?have=N skips the download when
//                               nothing changed and nothing is waiting here)
//   3. merge                    sync::merge(local, remote) — records by id;
//                               the result is shown if anything arrived
//   4. upload if needed         PUT /log {baseRevision: what we merged with}
//   5. someone wrote between    409 → back to 2 (at most 3 times)
//      2 and 4?
//
// The state is kept per DEVICE in an account file beside the log
// (ironlog.account.json): server, user, device token, and the last revision
// per server+user. Keying by server too is the second half of the §2f fix.
//
// A device's log belongs to the first account that signs in on it
// ("bound user"). Signing in as someone else is refused, so a partner can't
// pull the owner's log into her account by signing in on his PC.

#include <QDateTime>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QSet>
#include <QTimer>
#include <functional>

#include "core/Records.h"
#include "services/LoginKey.h"
#include "services/SyncClient.h"

namespace ironlog {

class Controller;

class SyncService : public QObject {
    Q_OBJECT
public:
    enum class State {
        SignedOut,   // no account on this device: "This phone only"
        Idle,        // signed in; last sync fine (or none yet)
        Syncing,
        Offline,     // the server didn't answer: retry later, data safe here
        Error,       // the server answered, but sync can't go on (see problem())
    };
    Q_ENUM(State)

    struct DeviceInfo {
        QString id;          // 12 hex characters
        QString label;       // "Android phone"
        QDateTime lastSeen;
        bool thisDevice = false;
    };

    // accountFile: this device's account and sync state (never exported).
    SyncService(Controller* controller, QString accountFile, QObject* parent = nullptr);
    ~SyncService() override;
    static SyncService* instance();

    // ---- what the screens show ----
    State state() const { return m_state; }
    bool signedIn() const { return !m_deviceToken.isEmpty(); }
    bool busy() const { return m_busy; }                 // signing in / joining
    QString user() const { return m_user; }
    QString server() const { return m_server; }
    QString boundUser() const { return m_boundUser; }
    qint64 lastSyncMs() const { return m_lastSyncMs; }   // 0 = never
    QString lastNote() const { return m_lastNote; }      // "2 sets arrived from your other device"
    QString problem() const { return m_problem; }        // for Offline / Error / remote sign-out
    bool dirty() const { return m_dirty; }               // local edits not uploaded yet
    QList<DeviceInfo> devices() const { return m_devices; }

    // ---- account (the screens: AC-1, AC-2, AC-3) ----
    // Finish with accountDone(code): "" = signed in. Codes: wrong, brake (see
    // retryAfter), network, bad_invite, taken, bad_username, weak, other_owner,
    // bad_server, server.
    void signIn(const QString& server, const QString& user, const QString& password);
    void join(const QString& server, const QString& invite, const QString& user, const QString& password);
    void signOut();   // this device only; the log stays here
    void syncNow();
    void refreshDevices();
    void revokeDevice(const QString& id);

    // Leaked-password list for join() (":/data/common-passwords.txt").
    void setLeakedList(QSet<QString> leaked) { m_leaked = std::move(leaked); }
    const QSet<QString>& leakedList() const { return m_leaked; }

    // Tests turn the timers off and drive sync themselves.
    void setAutoSync(bool on);
    // Tests: use fewer PBKDF2 rounds for NEW accounts (the server's minimum is 100,000).
    void setNewAccountIterations(int n) { m_newIterations = n; }

    static constexpr int kDebounceMs = 4000;          // after an edit
    static constexpr int kRetryMs = 60 * 1000;        // while offline
    static constexpr int kPeriodicMs = 10 * 60 * 1000;
    static constexpr int kMaxAttempts = 3;            // 409 loops per sync

signals:
    void changed();
    void accountDone(const QString& code, int retryAfter);
    void synced(bool ok, const QString& note);
    void devicesChanged();

private:
    // ---- the sync steps ----
    void sync();
    void withSession(std::function<void()> next);
    void pull();
    void push(qint64 baseRevision, const Log& log, int arrived);
    void finish(qint64 revision, int arrived);
    void fail(SyncClient::Reply r, const QString& where);
    void signedOutRemotely();

    // ---- account helpers ----
    void afterAuth(const SyncClient::Reply& r);
    void derive(const QString& password, const login::Kdf& kdf, std::function<void(QString)> next);
    void endAccount(const QString& code, int retryAfter = 0);
    bool readyFor(const QString& server, const QString& user);   // checks + sets the client

    // ---- persistence ----
    void load();
    void save() const;
    QString syncKey() const { return m_server + QLatin1Char('|') + m_user; }
    qint64 lastRevision() const;
    void setState(State s, const QString& problem = {});

    Controller* m_c;
    SyncClient m_client;
    QString m_file;

    QString m_server, m_user, m_boundUser, m_deviceToken, m_session;
    QJsonObject m_revisions;   // "server|user" → last revision seen
    qint64 m_lastSyncMs = 0;
    bool m_dirty = false;
    int m_edits = 0;           // counts local edits, to notice one during a PUT

    State m_state = State::SignedOut;
    QString m_lastNote, m_problem;
    bool m_busy = false;
    bool m_syncing = false, m_again = false, m_retriedAuth = false;
    int m_attempts = 0;
    int m_newIterations = login::kIterations;
    QSet<QString> m_leaked;
    QList<DeviceInfo> m_devices;

    bool m_auto = true;
    QTimer m_debounce, m_retry, m_periodic;
};

} // namespace ironlog

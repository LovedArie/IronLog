#pragma once
// SyncClient.h — the account on this device and the sync with the server
// (arc42 R3, §8.3, §8.8; ADR-015).
//
// The app works fully without it. Signed in, every change marks the log
// "dirty" and a sync follows a few seconds later:
//
//   GET /log?have=<revision I last saw>
//     204  nothing new on the server      → upload mine if it changed
//     200  someone else wrote             → sync::merge(mine, theirs), keep the
//                                           result here, upload it if it adds anything
//   PUT /log {baseRevision, data}
//     200  stored                         → done
//     409  another device was faster      → start again (download, merge, upload)
//
// There is no conflict screen: records merge by id (core/Sync.h). Nothing is
// ever replaced by an empty server copy: an empty server gets OUR log.
//
// The password never leaves the device (services/LoginKey.h).

#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QObject>
#include <QTimer>
#include <QVariant>
#include <functional>

#include "services/Controller.h"

namespace ironlog {

class SyncClient : public QObject {
    Q_OBJECT
public:
    enum class State { SignedOut, Synced, Syncing, Offline, Error };

    // Where the account lives between runs (the device's settings).
    struct Storage {
        std::function<QVariant(const QString& key, const QVariant& fallback)> get;
        std::function<void(const QString& key, const QVariant& value)> set;
    };

    SyncClient(Controller* controller, Storage storage, QObject* parent = nullptr);

    // "ironlog.example.com/" → "https://ironlog.example.com". http:// stays
    // only when typed (a test on your own network).
    static QString normalServer(const QString& typed);
    static QString deviceName();

    State state() const { return m_state; }
    bool signedIn() const { return !m_token.isEmpty(); }
    QString username() const { return m_user; }
    QString server() const { return m_server; }
    QString lastServer() const;            // the one typed last time, to pre-fill
    QString error() const { return m_error; }   // words for State::Error
    qint64 lastSyncMs() const { return m_lastSyncMs; }
    bool busy() const { return m_authBusy; }    // a join or sign-in is running
    const QList<QVariantMap>& devices() const { return m_devices; }

    // ---- account ----
    // Both answer with authDone(); `code` is "" on success, else one of
    // bad_invite · username_taken · bad_username · wrong_login · wait · offline · server.
    void join(const QString& server, const QString& invite, const QString& username, const QString& password);
    void signIn(const QString& server, const QString& username, const QString& password);
    void signOut();                         // this device; the log stays here
    void revokeDevice(const QString& id);   // another device of mine
    void refreshDevices();

    // ---- sync ----
    void syncNow();
    // Seconds between a change and its upload, and between background checks.
    void setTimings(int afterChangeMs, int pollMs);

signals:
    void changed();                                       // any property above
    void authDone(const QString& code, int waitSeconds, bool joined);
    void synced(int fromOtherDevices, bool byHand);       // a sync finished well
    void signedOutByServer();                             // this device's sign-in was ended elsewhere

private:
    using Reply = std::function<void(int status, const QJsonObject& json, int retryAfter)>;
    void call(const QByteArray& method, const QString& path, const QJsonObject& body, bool withToken, Reply reply);
    void authenticate(bool joining, const QString& server, const QString& invite, const QString& username,
                      const QString& password);
    void sendAuth(bool joining, const QString& invite, const QString& username, const QString& salt, int iterations,
                  const QString& key);
    void finishAuth(const QString& code, int wait, bool joined);
    void startSync(bool byHand);
    void download();
    void upload(const QByteArray& data);
    void endSync(State state, const QString& error = {}, int fromRemote = 0);
    void forget();                // drop the token, keep the log
    void setState(State s, const QString& error = {});
    void save();

    Controller* m_c;
    Storage m_store;
    QNetworkAccessManager m_net;
    QTimer m_afterChange, m_poll;

    QString m_server, m_user, m_token, m_deviceId, m_error;
    qint64 m_revision = 0;        // the server revision this device last matched
    qint64 m_lastSyncMs = 0;
    bool m_dirty = false;         // changed here since the last upload
    bool m_takeServerCopy = false;    // first sync as a DIFFERENT user: don't mix two people's logs
    bool m_serverProfileWins = false; // first sync after signing in to an existing account
    State m_state = State::SignedOut;
    QList<QVariantMap> m_devices;

    bool m_authBusy = false;
    bool m_syncing = false, m_byHand = false, m_again = false, m_applying = false;
    int m_round = 0;              // download→merge→upload rounds in this sync
    int m_fromRemote = 0;
};

} // namespace ironlog

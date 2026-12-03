#pragma once
// Backend.h — what ironlog-server knows: accounts, devices, and one log per
// user (arc42 §7.1, §8.3, §8.8). No sockets here: handle() turns a Request
// into a Response, so the rules are easy to read and to test.
//
// Files in the data folder (all written atomically with QSaveFile):
//   accounts.json        who exists, and what proves their login key
//   devices.json         signed-in devices; only a HASH of each token
//   logs/<user>.json     {"revision": n, "data": "<the log, opaque>"}
//
// The server never parses a training log: it stores the text it was given
// and a revision number. Each user reads and writes only their own log.

#include <QDateTime>
#include <QHash>
#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <functional>

#include "HttpServer.h"

namespace ironlog::server {

class Backend {
public:
    Backend(QString dataDir, QString invite, QString version);

    bool open(QString* error);          // creates the folder, loads the files
    Response handle(const Request& request);

    // ---- admin commands (run on the box, not over the network) ----
    QStringList usernames() const;
    // Sets a new password and signs every device out. False: no such user.
    bool resetPassword(const QString& username, const QString& password);

    // The login brake: this many wrong tries, then a wait (arc42 §8.8).
    static constexpr int kTriesBeforeWait = 3;
    static constexpr int kWaitSeconds = 60;
    // Tests replace the clock.
    std::function<qint64()> nowMs = [] { return QDateTime::currentMSecsSinceEpoch(); };

private:
    Response version() const;
    Response prelogin(const Request& r);
    Response registerUser(const Request& r);
    Response login(const Request& r);
    Response logout(const Request& r);
    Response account(const Request& r);
    Response revokeDevice(const Request& r, const QString& id);
    Response changePassword(const Request& r);
    Response getLog(const Request& r);
    Response putLog(const Request& r);

    // The device a request's token belongs to; empty object = not signed in.
    QJsonObject deviceFor(const Request& r, int* index = nullptr);
    QJsonObject newDevice(const QString& user, const QString& name, QString* token);
    void setVerifier(QJsonObject& user, const QString& loginKey) const;
    bool keyMatches(const QJsonObject& user, const QString& loginKey) const;
    int waitSeconds(const QString& brakeKey);
    void wrongTry(const QString& brakeKey);

    QString logPath(const QString& user) const;
    bool saveAccounts();
    bool saveDevices();

    QString m_dir, m_invite, m_version;
    QJsonObject m_users;       // name → {salt, iterations, verifierSalt, verifier, createdAt}
    QList<QJsonObject> m_devices;
    QByteArray m_secret;       // makes the fake salts for unknown usernames
    struct Brake { int tries = 0; qint64 untilMs = 0; };
    QHash<QString, Brake> m_brakes;
};

} // namespace ironlog::server

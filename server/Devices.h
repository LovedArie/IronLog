#pragma once
// Devices — remembered devices (devices.json).
//
// Signing in on a phone once should be enough. At login the app gets a
// DEVICE TOKEN: a random 32-byte secret it keeps, and later trades for a
// short-lived session token (POST /session) without asking for the password.
//
// Only a SHA-256 of each token is stored, like a password hash: a copy of
// devices.json (a backup, say) can't be used to sign in as anyone.
// The first 12 hex characters of the hash are the device's public "id",
// used by the Account screen to sign another device out.

#include <QDateTime>
#include <QList>
#include <QString>

namespace ironlog::server {

struct Device {
    QString tokenHash;   // hex SHA-256 of the raw token
    QString user;
    QString label;       // "Pixel 8", "Windows PC" — shown on the Account screen
    QDateTime created;
    QDateTime lastSeen;
    QString id() const { return tokenHash.left(12); }
};

class Devices {
public:
    explicit Devices(QString path) : m_path(std::move(path)) {}

    bool load(QString* error);

    // A new device for `user`; returns the RAW token ("" if it couldn't be saved).
    QString remember(const QString& user, const QString& label);

    // The user a raw token belongs to ("" if none) — and marks it seen now.
    QString userFor(const QString& rawToken);

    bool forget(const QString& rawToken);
    bool forgetById(const QString& user, const QString& id);   // only the user's own devices
    QList<Device> of(const QString& user) const;

private:
    bool save() const;
    static QString hash(const QString& rawToken);

    QString m_path;
    QList<Device> m_devices;
};

} // namespace ironlog::server

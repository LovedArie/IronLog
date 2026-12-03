#pragma once
// Accounts — who may sign in (accounts.json).
//
// THE PASSWORD NEVER GETS HERE (arc42 §8.8, ADR-033). The app turns the
// password into a 32-byte LOGIN KEY on the device:
//     master   = PBKDF2-HMAC-SHA256(password, salt, iterations)   (slow)
//     loginKey = HMAC-SHA256(master, "ironlog login key v1")        (fast)
// The server stores only SHA-256(keySalt + loginKey). A leaked accounts.json
// therefore gives an attacker no password and no login key; guessing the
// password still costs one full PBKDF2 per guess.
//
// The salt, KDF name and iteration count are stored per account and handed
// out by /prelogin, so a later switch to Argon2id (with the photo work, F21)
// is a per-account upgrade, not a flag day.

#include <QByteArray>
#include <QDateTime>
#include <QMap>
#include <QString>

namespace ironlog::server {

struct Account {
    QString user;            // lower-case, also the log's file name
    QString salt;            // hex, 16 bytes — chosen by the app at Join
    QString kdf;             // "pbkdf2-sha256"
    int iterations = 0;
    QString keySalt;         // hex, 16 bytes — the server's own salt for keyHash
    QString keyHash;         // hex SHA-256(keySalt bytes + loginKey bytes)
    QDateTime created;
};

class Accounts {
public:
    explicit Accounts(QString path) : m_path(std::move(path)) {}

    // False (with `error`) if the file exists but can't be read: the server
    // must not start and then overwrite it.
    bool load(QString* error);

    // "arie", "partner.2": 3–32 characters, a–z 0–9 . _ -, starting with a
    // letter or digit. Also safe as a file name (no "/", no "..").
    static bool validName(const QString& user);
    static QString normalize(const QString& user) { return user.trimmed().toLower(); }

    const Account* find(const QString& user) const;

    enum class AddResult { Ok, Taken, Failed };
    AddResult add(const QString& user, const QString& salt, const QString& kdf, int iterations,
                  const QString& loginKeyHex);

    // True if the login key matches. Unknown user → false (same time cost).
    bool check(const QString& user, const QString& loginKeyHex) const;

    int count() const { return m_accounts.size(); }

private:
    bool save() const;
    static QString hashKey(const QString& keySaltHex, const QString& loginKeyHex);

    QString m_path;
    QMap<QString, Account> m_accounts;
};

} // namespace ironlog::server

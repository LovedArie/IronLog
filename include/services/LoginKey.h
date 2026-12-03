#pragma once
// LoginKey — turn a password into the key that signs in (arc42 §8.8, ADR-033),
// and the password rules checked on the device (UI spec "Account screens").
//
// THE PASSWORD NEVER LEAVES THE DEVICE. Only this goes to the server:
//
//     master   = PBKDF2-HMAC-SHA256(password, salt, iterations)    slow on purpose
//     loginKey = HMAC-SHA256(master, "ironlog login key v1")        → 32 bytes, hex
//
// Why two steps: the master key will later have a second child, the LOCK key
// for the photo envelopes (arc42 §8.14), which must never be sent anywhere.
// Deriving both from one master is what lets one password do both jobs while
// the server only ever sees the first child. (libsodium's crypto_kdf plays the
// HMAC's part once photos arrive; ADR-033 explains the order.)
//
// PBKDF2 with 600,000 iterations takes about a second on a PC and a few on a
// phone: call loginKey() OFF the GUI thread or the app freezes.

#include <QSet>
#include <QString>

namespace ironlog::login {

constexpr const char* kKdf = "pbkdf2-sha256";
constexpr int kIterations = 600000;     // OWASP Password Storage Cheat Sheet, PBKDF2-HMAC-SHA256
constexpr int kMinPassword = 15;        // NIST SP 800-63B-4: password-only login → 15+
constexpr int kMaxPassword = 64;        // …and at least 64 must be allowed

struct Kdf {
    QString salt;                       // hex, 16 bytes
    QString name = QString::fromLatin1(kKdf);
    int iterations = kIterations;
};

// A fresh random salt for a new account (hex, 16 bytes).
QString newSalt();

// The login key as 64 hex characters; "" if the KDF is one this app doesn't know.
QString loginKey(const QString& password, const Kdf& kdf);

// NFKC: "ﬁ" and "fi", or a full-width "Ａ" and "A", are the same password on
// every keyboard (NIST asks for normalisation before hashing).
QString normalized(const QString& password);
int length(const QString& password);    // in characters (code points), after NFKC

enum class Problem { None, TooShort, TooLong, Leaked, LooksLikeUsername };
Problem check(const QString& password, const QString& username, const QSet<QString>& leaked);

// data/common-passwords.txt (":/data/common-passwords.txt" in the app).
QSet<QString> loadLeaked(const QString& path);

// Server address as typed → a URL. "ironlog.example.com" → "https://ironlog.example.com".
// No scheme means HTTPS: TickTimer guessed http://, Caddy answered with a
// redirect whose body was empty, and the app reported "unknown reply".
// http:// still works when typed, for a server on your own PC.
QString normalizeServer(const QString& typed);

// Same rule as the server (server/Accounts.cpp): 3–32 characters,
// a–z 0–9 . _ -, starting with a letter or digit. Checked after lower-casing.
bool validUsername(const QString& username);

// "Windows PC (DESKTOP-1)", "Android phone" — the name on the Account screen.
QString deviceLabel();

} // namespace ironlog::login

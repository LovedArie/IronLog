#pragma once
// LoginKey.h — turn a password into the key that is sent at login
// (arc42 §8.8). The PASSWORD never leaves the device: the device stretches it
// with a per-user salt, and only a sub-key of the result goes to the server.
//
//   master    = PBKDF2-HMAC-SHA256(password, salt, iterations)   slow on purpose
//   login key = HMAC-SHA256(master, "ironlog login key v1")      sent at login
//
// Header-only and Qt Core only, so the app and ironlog-server share one copy.
// The salt and the iteration count come from GET /prelogin, so the method can
// get stronger later without a new app.

#include <QByteArray>
#include <QCryptographicHash>
#include <QMessageAuthenticationCode>
#include <QRandomGenerator>
#include <QString>

namespace ironlog::auth {

constexpr int kIterations = 300000;       // new accounts; stored per user
constexpr int kMinPasswordLength = 15;    // NIST SP 800-63B: password-only login
constexpr int kMaxPasswordLength = 256;

// PBKDF2 (RFC 8018 §5.2) with HMAC-SHA256, one 32-byte block.
inline QByteArray pbkdf2Sha256(const QByteArray& password, const QByteArray& salt, int iterations) {
    QMessageAuthenticationCode mac(QCryptographicHash::Sha256, password);
    mac.addData(salt);
    mac.addData(QByteArray::fromHex("00000001"));   // block number 1, big-endian
    QByteArray u = mac.result();
    QByteArray out = u;
    for (int i = 1; i < iterations; ++i) {
        mac.reset();
        mac.addData(u);
        u = mac.result();
        for (int b = 0; b < out.size(); ++b) out[b] = static_cast<char>(out[b] ^ u[b]);
    }
    return out;
}

inline QByteArray b64(const QByteArray& bytes) {
    return bytes.toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals);
}
inline QByteArray unb64(const QByteArray& text) {
    return QByteArray::fromBase64(text, QByteArray::Base64UrlEncoding);
}

inline QByteArray randomBytes(int n) {
    QByteArray out(n, Qt::Uninitialized);
    QRandomGenerator* rng = QRandomGenerator::system();   // the OS's secure source
    for (int i = 0; i < n; ++i) out[i] = static_cast<char>(rng->bounded(256));
    return out;
}

// The login key as text (base64url). Slow: run it off the UI thread.
inline QString loginKey(const QString& password, const QString& saltB64, int iterations) {
    const QByteArray master = pbkdf2Sha256(password.toUtf8(), unb64(saltB64.toLatin1()), iterations);
    const QByteArray key = QMessageAuthenticationCode::hash("ironlog login key v1", master, QCryptographicHash::Sha256);
    return QString::fromLatin1(b64(key));
}

// Usernames are lowercase and file-name safe: the server names files after them.
inline QString normalUsername(const QString& name) { return name.trimmed().toLower(); }
inline bool validUsername(const QString& name) {
    if (name.size() < 3 || name.size() > 32) return false;
    for (const QChar c : name) {
        const bool ok = (c >= u'a' && c <= u'z') || (c >= u'0' && c <= u'9') || c == u'_' || c == u'-';
        if (!ok) return false;
    }
    return true;
}

// Compare without stopping at the first different byte (no timing hint).
inline bool sameBytes(const QByteArray& a, const QByteArray& b) {
    if (a.size() != b.size()) return false;
    unsigned char diff = 0;
    for (int i = 0; i < a.size(); ++i) diff |= static_cast<unsigned char>(a[i] ^ b[i]);
    return diff == 0;
}

} // namespace ironlog::auth

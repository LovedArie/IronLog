#pragma once
// JsonFile — read and write one JSON object file, safely.
//
// Every store on the server goes through these two functions, so the two
// rules below hold everywhere instead of being remembered per store:
//   * WRITES ARE ATOMIC (QSaveFile): the new file is written beside the old
//     one and renamed over it only when complete. A crash or a full disk
//     mid-write leaves the old file intact. (TickTimer wrote accounts.json
//     with a plain truncating QFile and documented the risk; here it's fixed
//     from day one.)
//   * AN UNREADABLE FILE IS AN ERROR, never "empty". The server refuses to
//     start rather than treat a damaged accounts.json as "no accounts" and
//     overwrite it on the next registration.

#include <QJsonObject>
#include <QString>

namespace ironlog::server {

enum class ReadStatus { Ok, Missing, Unreadable };

struct ReadResult {
    ReadStatus status = ReadStatus::Missing;
    QJsonObject object;
    QString error;   // for Unreadable: what went wrong, for the journal
};

ReadResult readJson(const QString& path);
bool writeJson(const QString& path, const QJsonObject& object, QString* error = nullptr);

// Lower-case hex of `n` random bytes from the operating system's CSPRNG.
QString randomHex(int n);

// True if `s` is exactly `n` bytes of hex (2n characters).
bool isHex(const QString& s, int n);

// Equal in time that does not depend on WHERE the first difference is, so a
// network attacker can't learn a secret one byte at a time from timings.
bool constantTimeEqual(const QByteArray& a, const QByteArray& b);

} // namespace ironlog::server

#pragma once
// LogStore — one file per user: logs/<user>.json = {revision, updated, data}.
//
// `data` is OPAQUE: a string the server stores and hands back, never parsed
// (arc42 §8.3). Today it is the log's JSON text; if the log is ever
// encrypted (F16's open question) it becomes ciphertext and nothing here
// changes. The server doesn't even link the training core.
//
// `revision` counts writes. It is how two devices notice each other: a PUT
// names the revision it was based on, and a stale one gets 409.

#include <QDateTime>
#include <QString>

namespace ironlog::server {

class LogStore {
public:
    explicit LogStore(QString dir) : m_dir(std::move(dir)) {}

    struct Entry {
        qint64 revision = 0;   // 0 = never written (a new account)
        QString data;          // "" when revision is 0
        QDateTime updated;
        bool readable = true;  // false: the file exists but is damaged
    };
    Entry get(const QString& user) const;

    // Stores `data` as revision + 1 and returns the new revision.
    // -1 if the file couldn't be written (the old one is still there).
    qint64 put(const QString& user, const QString& data);

    QString pathOf(const QString& user) const;

private:
    QString m_dir;
};

} // namespace ironlog::server

#pragma once
// ZipWriter.h — a minimal zip file writer (Qt has no public zip API).
// Files are STORED, not compressed: CSV exports are small, and "stored" is
// the simplest form every unzip tool reads. One CRC-32 per file.

#include <QByteArray>
#include <QDateTime>
#include <QList>
#include <QString>

namespace ironlog {

quint32 crc32(const QByteArray& data);

class ZipWriter {
public:
    // `stamp` is the modified time written for every file.
    explicit ZipWriter(const QDateTime& stamp) : m_stamp(stamp) {}
    void add(const QString& name, const QByteArray& data);
    // The whole archive: local headers + data, the central directory, the end record.
    QByteArray finish() const;
    int count() const { return static_cast<int>(m_entries.size()); }

private:
    struct Entry {
        QByteArray name;   // UTF-8
        QByteArray data;
        quint32 crc = 0;
    };
    QList<Entry> m_entries;
    QDateTime m_stamp;
};

} // namespace ironlog

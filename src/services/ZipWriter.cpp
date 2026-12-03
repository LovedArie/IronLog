#include "services/ZipWriter.h"

#include <array>

namespace ironlog {

namespace {

// Little-endian writers: zip stores every number low byte first.
void u16(QByteArray& out, quint16 v) {
    out.append(static_cast<char>(v & 0xFF));
    out.append(static_cast<char>(v >> 8));
}
void u32(QByteArray& out, quint32 v) {
    u16(out, static_cast<quint16>(v & 0xFFFF));
    u16(out, static_cast<quint16>(v >> 16));
}

constexpr quint16 kVersion = 20;        // zip 2.0: the plainest form
constexpr quint16 kUtf8Names = 0x0800;  // bit 11: file names are UTF-8

} // namespace

quint32 crc32(const QByteArray& data) {
    static const std::array<quint32, 256> table = [] {
        std::array<quint32, 256> t{};
        for (quint32 i = 0; i < 256; ++i) {
            quint32 c = i;
            for (int k = 0; k < 8; ++k) c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            t[i] = c;
        }
        return t;
    }();
    quint32 crc = 0xFFFFFFFFu;
    for (char ch : data) crc = table[(crc ^ static_cast<quint8>(ch)) & 0xFF] ^ (crc >> 8);
    return crc ^ 0xFFFFFFFFu;
}

void ZipWriter::add(const QString& name, const QByteArray& data) {
    m_entries.append({name.toUtf8(), data, crc32(data)});
}

QByteArray ZipWriter::finish() const {
    // MS-DOS date and time (2-second steps, years from 1980).
    const QDate d = m_stamp.date();
    const QTime t = m_stamp.time();
    const quint16 dosTime = static_cast<quint16>((t.hour() << 11) | (t.minute() << 5) | (t.second() / 2));
    const quint16 dosDate = static_cast<quint16>(((qMax(1980, d.year()) - 1980) << 9) | (d.month() << 5) | d.day());

    QByteArray out, directory;
    for (const Entry& e : m_entries) {
        const quint32 offset = static_cast<quint32>(out.size());
        const quint32 size = static_cast<quint32>(e.data.size());

        u32(out, 0x04034b50);   // local file header
        u16(out, kVersion); u16(out, kUtf8Names); u16(out, 0 /* stored */);
        u16(out, dosTime); u16(out, dosDate);
        u32(out, e.crc); u32(out, size); u32(out, size);
        u16(out, static_cast<quint16>(e.name.size())); u16(out, 0);
        out.append(e.name);
        out.append(e.data);

        u32(directory, 0x02014b50);   // central directory entry
        u16(directory, kVersion); u16(directory, kVersion); u16(directory, kUtf8Names); u16(directory, 0);
        u16(directory, dosTime); u16(directory, dosDate);
        u32(directory, e.crc); u32(directory, size); u32(directory, size);
        u16(directory, static_cast<quint16>(e.name.size()));
        u16(directory, 0); u16(directory, 0);   // extra, comment
        u16(directory, 0); u16(directory, 0);   // disk number, internal attributes
        u32(directory, 0);                      // external attributes
        u32(directory, offset);
        directory.append(e.name);
    }

    const quint32 directoryOffset = static_cast<quint32>(out.size());
    out.append(directory);
    u32(out, 0x06054b50);   // end of central directory
    u16(out, 0); u16(out, 0);
    u16(out, static_cast<quint16>(m_entries.size())); u16(out, static_cast<quint16>(m_entries.size()));
    u32(out, static_cast<quint32>(directory.size()));
    u32(out, directoryOffset);
    u16(out, 0);
    return out;
}

} // namespace ironlog

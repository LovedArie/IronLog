// test_export.cpp — the zip writer and the CSV export file (F4).

#include "catch.hpp"

#include <QDateTime>
#include <QFile>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>

#include "core/Csv.h"
#include "core/SampleData.h"
#include "services/Exporter.h"
#include "services/LogJson.h"
#include "services/ZipWriter.h"

using namespace ironlog;

namespace {

const Date kToday{2026, 11, 23};

quint32 le32(const QByteArray& b, qsizetype at) {
    return static_cast<quint32>(static_cast<quint8>(b[at])) | (static_cast<quint32>(static_cast<quint8>(b[at + 1])) << 8)
         | (static_cast<quint32>(static_cast<quint8>(b[at + 2])) << 16)
         | (static_cast<quint32>(static_cast<quint8>(b[at + 3])) << 24);
}
quint16 le16(const QByteArray& b, qsizetype at) {
    return static_cast<quint16>(static_cast<quint8>(b[at]) | (static_cast<quint8>(b[at + 1]) << 8));
}

Catalog catalog() {
    Catalog c;
    REQUIRE(loadCatalog(c, QStringLiteral(IRONLOG_SOURCE_DIR "/data")));
    return c;
}

} // namespace

TEST_CASE("Zip: CRC-32 matches the standard check value", "[zip]") {
    CHECK(crc32("123456789") == 0xCBF43926u);
    CHECK(crc32("") == 0u);
}

TEST_CASE("Zip: every file has a local header and a central directory entry that agree", "[zip]") {
    ZipWriter zip(QDateTime(QDate(2026, 11, 23), QTime(18, 4, 10)));
    zip.add("a.csv", "x,y\n1,2\n");
    zip.add(QString::fromUtf8("\xC3\xBCn\xC3\xAF.csv"), "hello");
    const QByteArray bytes = zip.finish();

    // End record: the last 22 bytes.
    const qsizetype end = bytes.size() - 22;
    REQUIRE(end > 0);
    CHECK(le32(bytes, end) == 0x06054b50u);
    CHECK(le16(bytes, end + 8) == 2);
    CHECK(le16(bytes, end + 10) == 2);
    const quint32 dirSize = le32(bytes, end + 12), dirOffset = le32(bytes, end + 16);
    CHECK(dirOffset + dirSize == static_cast<quint32>(end));

    // Walk the central directory; each entry points at a matching local header.
    qsizetype at = dirOffset;
    const QList<QByteArray> names{"a.csv", "\xC3\xBCn\xC3\xAF.csv"}, datas{"x,y\n1,2\n", "hello"};
    for (int i = 0; i < 2; ++i) {
        REQUIRE(le32(bytes, at) == 0x02014b50u);
        CHECK(le16(bytes, at + 10) == 0);                       // stored
        CHECK(le32(bytes, at + 16) == crc32(datas[i]));
        CHECK(le32(bytes, at + 20) == static_cast<quint32>(datas[i].size()));
        const quint16 nameLen = le16(bytes, at + 28);
        CHECK(bytes.mid(at + 46, nameLen) == names[i]);
        const quint32 local = le32(bytes, at + 42);
        REQUIRE(le32(bytes, local) == 0x04034b50u);
        CHECK(bytes.mid(local + 30 + nameLen, datas[i].size()) == datas[i]);
        at += 46 + nameLen;
    }
    CHECK(at == end);
}

TEST_CASE("Export: one zip named after today, one CSV per record type, no photos", "[export]") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    Log log = makeSampleLog(kToday);
    ProgressPhoto p;
    p.id = "p"; p.date = kToday.addDays(-1); p.pose = "front"; p.fileRef = "SECRET.jpg";
    log.photos.push_back(p);
    const Catalog c = catalog();

    QString error;
    const QString path = exportCsvZip(log, c, dir.filePath("out"), kToday, &error);
    INFO(error.toStdString());
    REQUIRE_FALSE(path.isEmpty());
    CHECK(path.endsWith("ironlog-2026-11-23.zip"));
    QFile f(path);
    REQUIRE(f.open(QIODevice::ReadOnly));
    const QByteArray bytes = f.readAll();
    CHECK(le16(bytes, bytes.size() - 22 + 10) == csv::exportAll(log, c).size());
    CHECK(bytes.contains("sets.csv"));
    CHECK(bytes.contains("date,time,exercise,set,weight,unit,reps,rir,note"));
    CHECK_FALSE(bytes.contains("SECRET"));

    // If Python is around, let a real unzip library check the archive too.
    const QString python = QStandardPaths::findExecutable("python");
    if (!python.isEmpty()) {
        QProcess proc;
        proc.start(python, {"-I", "-c",
            "import sys, zipfile; z = zipfile.ZipFile(sys.argv[1]); assert z.testzip() is None; print(','.join(z.namelist()))",
            path});
        if (proc.waitForFinished(20000) && proc.exitStatus() == QProcess::NormalExit) {
            INFO(proc.readAllStandardError().toStdString());
            CHECK(proc.exitCode() == 0);
            CHECK(proc.readAllStandardOutput().trimmed() ==
                  "sets.csv,cardio.csv,stretching.csv,body-check-ins.csv,pain-reports.csv,sessions.csv,goal-tests.csv");
        }
    }
}

TEST_CASE("Export: no folder gives an error, not a file", "[export]") {
    QString error;
    CHECK(exportCsvZip(Log{}, Catalog{}, QString(), kToday, &error).isEmpty());
    CHECK_FALSE(error.isEmpty());
}

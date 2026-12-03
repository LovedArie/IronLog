// test_online.cpp — the REAL server, the REAL sync client, two "devices".
//
// Each test starts ironlog-server as a separate process on a free port with
// an empty data folder, then drives SyncService instances against it. Each
// "device" is a Controller + SyncService with its own temporary folder,
// exactly like two app windows started with different --data files.
//
// This is ROLLOUT Stage 1 (two windows on one PC), automated.

#include "catch.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QTcpServer>
#include <QTemporaryDir>
#include <functional>
#include <memory>

#include "core/SampleData.h"
#include "core/Sync.h"
#include "services/Controller.h"
#include "services/LogJson.h"
#include "services/LoginKey.h"
#include "services/SyncClient.h"
#include "services/SyncService.h"

using namespace ironlog;

namespace {

const QString kDataDir = QStringLiteral(IRONLOG_SOURCE_DIR "/data");
const QString kInvite = QStringLiteral("test-invite");
const QString kPassword = QStringLiteral("purple lunges before breakfast");
constexpr int kTestIterations = 100000;   // the server's minimum; keeps the suite fast

void ensureApp() {
    static int argc = 1;
    static char name[] = "test_online";
    static char* argv[] = {name, nullptr};
    static QCoreApplication* app = QCoreApplication::instance() ? nullptr : new QCoreApplication(argc, argv);
    (void)app;
}

// Runs the event loop until `done()` or the timeout.
bool waitUntil(const std::function<bool()>& done, int ms = 20000) {
    QElapsedTimer t;
    t.start();
    while (!done() && t.elapsed() < ms) QCoreApplication::processEvents(QEventLoop::AllEvents | QEventLoop::WaitForMoreEvents, 20);
    return done();
}

quint16 freePort() {
    QTcpServer probe;
    probe.listen(QHostAddress::LocalHost, 0);
    return probe.serverPort();
}

class LiveServer {
public:
    explicit LiveServer(QString dataDir = {}) : m_port(freePort()) {
        m_data = dataDir.isEmpty() ? m_tmp.path() : dataDir;
        start();
    }
    ~LiveServer() { stop(); }

    void start() {
        m_proc = std::make_unique<QProcess>();
        m_proc->setProcessChannelMode(QProcess::MergedChannels);
        m_proc->start(QStringLiteral(IRONLOG_SERVER_EXE),
                      {"--data", m_data, "--port", QString::number(m_port), "--invite", kInvite});
        REQUIRE(m_proc->waitForStarted(5000));
        // The banner's first line says the server is listening.
        REQUIRE(waitUntil([&] { return m_proc->canReadLine() || m_proc->state() != QProcess::Running; }, 5000));
        const QString first = QString::fromUtf8(m_proc->readLine());
        INFO(first.toStdString());
        REQUIRE(first.contains(QStringLiteral("listening on 127.0.0.1:%1").arg(m_port)));
    }
    void stop() {
        if (!m_proc) return;
        m_proc->kill();
        m_proc->waitForFinished(3000);
        m_proc.reset();
    }
    QString url() const { return QStringLiteral("http://127.0.0.1:%1").arg(m_port); }
    QString dataDir() const { return m_data; }

private:
    QTemporaryDir m_tmp;
    QString m_data;
    quint16 m_port;
    std::unique_ptr<QProcess> m_proc;
};

// One device: its own log, its own account file — like `IronLog --data <file>`.
struct Device {
    QTemporaryDir dir;
    std::unique_ptr<Controller> c;
    std::unique_ptr<SyncService> s;
    QString lastCode;
    int retryAfter = 0;
    int accountAnswers = 0, syncAnswers = 0;
    bool lastSyncOk = false;

    Device() {
        c = std::make_unique<Controller>(dir.filePath("ironlog.json"), kDataDir);
        REQUIRE(c->open());
        s = std::make_unique<SyncService>(c.get(), dir.filePath("ironlog.account.json"));
        s->setAutoSync(false);
        s->setNewAccountIterations(kTestIterations);
        QObject::connect(s.get(), &SyncService::accountDone, [this](const QString& code, int retry) {
            lastCode = code;
            retryAfter = retry;
            ++accountAnswers;
        });
        QObject::connect(s.get(), &SyncService::synced, [this](bool ok, const QString&) {
            lastSyncOk = ok;
            ++syncAnswers;
        });
    }

    QString join(const LiveServer& srv, const QString& user, const QString& password = kPassword,
                 const QString& invite = kInvite) {
        const int before = accountAnswers;
        s->join(srv.url(), invite, user, password);
        REQUIRE(waitUntil([&] { return accountAnswers > before; }));
        if (lastCode.isEmpty()) settle();   // a successful join starts a sync
        return lastCode;
    }
    QString signIn(const LiveServer& srv, const QString& user, const QString& password = kPassword) {
        const int before = accountAnswers;
        s->signIn(srv.url(), user, password);
        REQUIRE(waitUntil([&] { return accountAnswers > before; }));
        if (lastCode.isEmpty()) settle();
        return lastCode;
    }
    bool sync() {
        const int before = syncAnswers;
        s->syncNow();
        REQUIRE(waitUntil([&] { return syncAnswers > before; }));
        settle();
        return lastSyncOk;
    }
    // Wait until no sync is running (a sync may queue one more).
    void settle() { waitUntil([&] { return s->state() != SyncService::State::Syncing; }); }

    void addSet(const char* exercise, int reps) {
        c->change("Add set", [&](Log& log) {
            StrengthSet set;
            set.date = c->today();
            set.exerciseId = exercise;
            set.weight = 20;
            set.reps = reps;
            log.sets.push_back(set);
        });
    }
    std::vector<StrengthSet> live() const {
        std::vector<StrengthSet> out;
        for (const auto& set : c->log().sets)
            if (!set.deleted) out.push_back(set);
        return out;
    }
    bool hasLive(const Id& id) const {
        for (const auto& set : live())
            if (set.id == id) return true;
        return false;
    }
};

QJsonObject serverFile(const LiveServer& srv, const QString& user) {
    QFile f(QDir(srv.dataDir()).filePath("logs/" + user + ".json"));
    if (!f.open(QIODevice::ReadOnly)) return {};
    return QJsonDocument::fromJson(f.readAll()).object();
}

} // namespace

TEST_CASE("Online: join on one device, sign in on another, the log arrives", "[online]") {
    ensureApp();
    LiveServer srv;
    Device phone, pc;

    phone.addSet("dbbench", 8);
    phone.addSet("dbrow", 10);
    CHECK(phone.join(srv, "Arie") == "");          // names are lower-cased
    CHECK(phone.s->user() == "arie");
    CHECK(phone.s->state() == SyncService::State::Idle);
    CHECK_FALSE(phone.s->dirty());

    // The server holds the log as an opaque string, revision 1.
    const QJsonObject file = serverFile(srv, "arie");
    CHECK(file.value("revision").toInt() == 1);
    REQUIRE(file.value("data").isString());
    CHECK(file.value("data").toString().contains("dbbench"));

    CHECK(pc.signIn(srv, "arie") == "");
    REQUIRE(pc.live().size() == 2);
    CHECK(pc.s->lastNote() == "2 changes from your other device");
}

TEST_CASE("Online: both devices add while apart; after syncing both have everything", "[online]") {
    ensureApp();
    LiveServer srv;
    Device phone, pc;
    REQUIRE(phone.join(srv, "arie") == "");
    REQUIRE(pc.signIn(srv, "arie") == "");

    const qint64 start = serverFile(srv, "arie").value("revision").toInteger();
    phone.addSet("dbbench", 8);    // at the gym
    pc.addSet("dbrow", 12);        // at home, same evening
    CHECK(phone.sync());
    CHECK(pc.sync());              // merges the phone's set, uploads its own
    CHECK(phone.sync());           // fetches the PC's set — and uploads nothing
    CHECK(phone.live().size() == 2);
    CHECK(pc.live().size() == 2);
    CHECK(serverFile(srv, "arie").value("revision").toInteger() == start + 2);
}

TEST_CASE("Online: a write between GET and PUT gets 409, and the retry merges it", "[online]") {
    ensureApp();
    LiveServer srv;
    Device phone, pc;
    REQUIRE(phone.join(srv, "arie") == "");
    REQUIRE(pc.signIn(srv, "arie") == "");

    phone.addSet("dbbench", 8);
    pc.addSet("dbrow", 12);
    // Start both syncs at once: one of the PUTs is based on a stale revision.
    int done = 0;
    auto a = QObject::connect(phone.s.get(), &SyncService::synced, [&] { ++done; });
    auto b = QObject::connect(pc.s.get(), &SyncService::synced, [&] { ++done; });
    phone.s->syncNow();
    pc.s->syncNow();
    REQUIRE(waitUntil([&] { return done >= 2; }));
    QObject::disconnect(a);
    QObject::disconnect(b);
    phone.settle();
    pc.settle();
    CHECK(phone.sync());
    CHECK(pc.sync());
    CHECK(phone.live().size() == 2);
    CHECK(pc.live().size() == 2);
}

TEST_CASE("Online: a delete and an undo reach the other device", "[online]") {
    ensureApp();
    LiveServer srv;
    Device phone, pc;
    REQUIRE(phone.join(srv, "arie") == "");
    REQUIRE(pc.signIn(srv, "arie") == "");

    phone.addSet("dbbench", 8);
    phone.addSet("dbrow", 10);
    REQUIRE(phone.sync());
    REQUIRE(pc.sync());
    REQUIRE(pc.live().size() == 2);
    const Id bench = phone.c->log().sets[0].id;

    // Delete on the PC (a tombstone, as LogVM does).
    pc.c->change("Delete set", [&](Log& log) { findById(log.sets, bench)->deleted = true; });
    REQUIRE(pc.sync());
    REQUIRE(phone.sync());
    CHECK_FALSE(phone.hasLive(bench));

    // Undo on the phone of a set that already synced: it must not come back.
    phone.addSet("dbcurl", 12);
    REQUIRE(phone.sync());
    REQUIRE(pc.sync());
    REQUIRE(pc.live().size() == 2);
    phone.c->undoStack()->undo();
    CHECK(phone.live().size() == 1);
    REQUIRE(phone.sync());
    REQUIRE(pc.sync());
    CHECK(pc.live().size() == 1);
    REQUIRE(phone.sync());
    CHECK(phone.live().size() == 1);   // and the server didn't bring it back
}

TEST_CASE("Online: wrong password three times, then the brake", "[online][auth]") {
    ensureApp();
    LiveServer srv;
    Device phone, stranger;
    REQUIRE(phone.join(srv, "arie") == "");
    CHECK(stranger.signIn(srv, "arie", "not the password at all") == "wrong");
    CHECK(stranger.signIn(srv, "arie", "not the password at all") == "wrong");
    CHECK(stranger.signIn(srv, "nobody-here", "not the password at all") == "wrong");   // same answer
    CHECK(stranger.signIn(srv, "arie", kPassword) == "brake");                           // even the right one waits
    CHECK(stranger.retryAfter > 0);
    CHECK(stranger.retryAfter <= 60);
    CHECK_FALSE(stranger.s->signedIn());
}

TEST_CASE("Online: invite, taken name, weak password, bad server", "[online][auth]") {
    ensureApp();
    LiveServer srv;
    Device a, b;
    CHECK(a.join(srv, "arie", kPassword, "wrong-invite") == "bad_invite");
    CHECK(a.join(srv, "arie") == "");
    CHECK(b.join(srv, "arie") == "taken");
    CHECK(b.join(srv, "partner", "short") == "weak");             // checked on the device
    CHECK(b.join(srv, "partner", "partnerpartnerpartner") == "weak");
    CHECK(b.join(srv, "x") == "bad_username");
    b.s->signIn("ftp://nope", "partner", kPassword);
    REQUIRE(waitUntil([&] { return b.lastCode == "bad_server"; }));
}

TEST_CASE("Online: a device's log belongs to its first account", "[online][auth]") {
    ensureApp();
    LiveServer srv;
    Device pc, partnerPhone;
    REQUIRE(partnerPhone.join(srv, "partner") == "");
    pc.addSet("dbbench", 8);
    REQUIRE(pc.join(srv, "arie") == "");
    pc.s->signOut();
    CHECK_FALSE(pc.s->signedIn());
    CHECK(pc.live().size() == 1);                       // signing out keeps the log
    CHECK(pc.signIn(srv, "partner") == "other_owner");  // not into HER account
    CHECK(pc.signIn(srv, "arie") == "");                // back in as the owner
}

TEST_CASE("Online: sample data never goes to the server", "[online]") {
    ensureApp();
    LiveServer srv;
    Device phone;
    phone.c->replaceLog("Load sample data", makeSampleLog(phone.c->today()));
    REQUIRE(sync::hasDemo(phone.c->log()));
    phone.addSet("dbbench", 8);                         // one real set
    REQUIRE(phone.join(srv, "arie") == "");
    CHECK_FALSE(sync::hasDemo(phone.c->log()));
    REQUIRE(phone.live().size() == 1);
    CHECK_FALSE(serverFile(srv, "arie").value("data").toString().contains("demo-"));
}

TEST_CASE("Online: another device signs this one out", "[online][devices]") {
    ensureApp();
    LiveServer srv;
    Device phone, pc;
    REQUIRE(phone.join(srv, "arie") == "");
    REQUIRE(pc.signIn(srv, "arie") == "");

    int changed = 0;
    QObject::connect(phone.s.get(), &SyncService::devicesChanged, [&] { ++changed; });
    phone.s->refreshDevices();
    REQUIRE(waitUntil([&] { return changed > 0; }));
    const auto devices = phone.s->devices();
    REQUIRE(devices.size() == 2);
    CHECK(devices[0].thisDevice);
    CHECK_FALSE(devices[1].thisDevice);

    phone.s->revokeDevice(devices[1].id);
    REQUIRE(waitUntil([&] { return phone.s->devices().size() == 1; }));

    pc.addSet("dbrow", 10);
    // The PC's session is still alive until the server restarts, so make it
    // ask for a new one, as it would on its next start.
    pc.s.reset();
    pc.s = std::make_unique<SyncService>(pc.c.get(), pc.dir.filePath("ironlog.account.json"));
    pc.s->setAutoSync(false);
    bool done = false;
    QObject::connect(pc.s.get(), &SyncService::synced, [&] { done = true; });
    pc.s->syncNow();
    REQUIRE(waitUntil([&] { return done; }));
    CHECK(pc.s->state() == SyncService::State::SignedOut);
    CHECK(pc.s->problem().contains("signed out from another device"));
    CHECK(pc.live().size() == 1);                       // its own copy stays
}

// TickTimer ROLLOUT §2f: moving to a new, empty server must upload, never empty the device.
TEST_CASE("Online: moving to a new empty server uploads everything", "[online][trap]") {
    ensureApp();
    LiveServer oldServer;
    Device phone;
    phone.addSet("dbbench", 8);
    phone.addSet("dbrow", 10);
    REQUIRE(phone.join(oldServer, "arie") == "");
    REQUIRE(phone.sync());
    phone.s->signOut();

    LiveServer newServer;                               // never heard of arie, revision 0
    REQUIRE(phone.join(newServer, "arie") == "");
    CHECK(phone.live().size() == 2);                    // nothing lost here…
    const QJsonObject file = serverFile(newServer, "arie");
    CHECK(file.value("revision").toInt() == 1);         // …and everything went up
    CHECK(file.value("data").toString().contains("dbrow"));
}

TEST_CASE("Online: server restart forgets sessions; devices carry on by themselves", "[online]") {
    ensureApp();
    auto srv = std::make_unique<LiveServer>();
    Device phone;
    REQUIRE(phone.join(*srv, "arie") == "");
    phone.addSet("dbbench", 8);

    srv->stop();
    CHECK_FALSE(phone.sync());
    CHECK(phone.s->state() == SyncService::State::Offline);
    CHECK(phone.s->dirty());                           // still waiting to go up

    srv->start();                                       // same port, same data
    CHECK(phone.sync());                                // 401 → new session → done
    CHECK(phone.s->state() == SyncService::State::Idle);
    CHECK_FALSE(phone.s->dirty());
}

TEST_CASE("Online: a log written by a newer app is never overwritten", "[online][trap]") {
    ensureApp();
    LiveServer srv;
    Device phone;
    REQUIRE(phone.join(srv, "arie") == "");
    phone.addSet("dbbench", 8);
    REQUIRE(phone.sync());

    // A "newer app" writes schema 99 straight through the API.
    SyncClient raw;
    raw.setServer(srv.url());
    QString token, salt;
    bool done = false;
    raw.get("/prelogin?user=arie", [&](const SyncClient::Reply& r) { salt = r.body.value("salt").toString(); done = true; });
    REQUIRE(waitUntil([&] { return done; }));
    login::Kdf kdf;
    kdf.salt = salt;
    kdf.iterations = kTestIterations;
    done = false;
    raw.post("/login", {{"username", "arie"}, {"loginKey", login::loginKey(kPassword, kdf)}, {"device", "test"}},
             [&](const SyncClient::Reply& r) { token = r.body.value("token").toString(); done = true; });
    REQUIRE(waitUntil([&] { return done; }));
    REQUIRE_FALSE(token.isEmpty());
    raw.setToken(token);
    const qint64 rev = serverFile(srv, "arie").value("revision").toInteger();
    done = false;
    raw.put("/log", {{"baseRevision", rev}, {"data", R"({"schemaVersion": 99, "future": true})"}},
            [&](const SyncClient::Reply&) { done = true; });
    REQUIRE(waitUntil([&] { return done; }));

    phone.addSet("dbrow", 10);
    CHECK_FALSE(phone.sync());
    CHECK(phone.s->state() == SyncService::State::Error);
    CHECK(phone.s->problem().contains("newer IronLog"));
    CHECK(serverFile(srv, "arie").value("data").toString().contains("future"));   // untouched
    CHECK(phone.live().size() == 2);                                              // and so is the phone
}

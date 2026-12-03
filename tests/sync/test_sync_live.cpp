// test_sync_live.cpp — the sync client against a REAL ironlog-server process
// (backlog F15: "live test against a real process"). Each test starts its own
// server on a free port with an empty data folder, so tests don't share state.
//
// main() is in sync_main.cpp: QNetworkAccessManager needs a QCoreApplication.

#include "catch.hpp"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QProcess>
#include <QTcpServer>
#include <QTemporaryDir>
#include <QTimer>

#include "core/SampleData.h"
#include "services/Controller.h"
#include "services/LogJson.h"
#include "services/LoginKey.h"
#include "services/SyncClient.h"

using namespace ironlog;

namespace {

const Date kToday{2026, 11, 23};
const QString kPassword = QStringLiteral("correct horse battery staple");
const QString kInvite = QStringLiteral("TEST-INVITE");

// Run the event loop until `done` is true (or fail after `ms`).
bool waitFor(const std::function<bool()>& done, int ms = 20000) {
    QElapsedTimer timer;
    timer.start();
    while (!done()) {
        if (timer.elapsed() > ms) return false;
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    }
    return true;
}

quint16 freePort() {
    QTcpServer probe;
    probe.listen(QHostAddress::LocalHost, 0);
    return probe.serverPort();
}

struct Server {
    QTemporaryDir dir;
    QProcess process;
    quint16 port = 0;
    QString url;

    explicit Server(bool withInvite = true) { start(withInvite); }
    ~Server() { stop(); }
    void start(bool withInvite = true) {
        if (!port) port = freePort();
        url = QStringLiteral("http://127.0.0.1:%1").arg(port);
        QStringList args{"--bind", "127.0.0.1", "--port", QString::number(port), "--data", dir.path()};
        if (withInvite) args << "--invite" << kInvite;
        process.setProcessChannelMode(QProcess::MergedChannels);
        process.start(QStringLiteral(IRONLOG_SERVER_EXE), args);
        REQUIRE(process.waitForStarted(5000));
        REQUIRE(waitFor([&] { return process.canReadLine() || process.state() != QProcess::Running; }, 8000));
        REQUIRE(process.state() == QProcess::Running);
    }
    void stop() {
        process.kill();
        process.waitForFinished(3000);
    }
};

// A plain HTTP call, to test the server without the client.
struct Answer { int status = 0; QJsonObject json; int retryAfter = 0; };
Answer http(const QString& url, const QByteArray& method, const QJsonObject& body = {}, const QString& token = {}) {
    static QNetworkAccessManager net;
    QNetworkRequest request{QUrl(url)};
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    if (!token.isEmpty()) request.setRawHeader("Authorization", "Bearer " + token.toLatin1());
    net.clearConnectionCache();
    QNetworkReply* reply = net.sendCustomRequest(request, method, body.isEmpty() ? QByteArray() : QJsonDocument(body).toJson());
    bool finished = false;
    QObject::connect(reply, &QNetworkReply::finished, [&] { finished = true; });
    REQUIRE(waitFor([&] { return finished; }));
    Answer a;
    a.status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    a.json = QJsonDocument::fromJson(reply->readAll()).object();
    a.retryAfter = reply->rawHeader("Retry-After").toInt();
    reply->deleteLater();
    return a;
}

// A cheap but valid account, made without the slow password stretch.
QJsonObject registerBody(const QString& user, const QString& key = {}) {
    return {{"invite", kInvite}, {"username", user}, {"salt", QString::fromLatin1(auth::b64(auth::randomBytes(16)))},
            {"iterations", 100000}, {"loginKey", key.isEmpty() ? QString::fromLatin1(auth::b64(auth::randomBytes(32))) : key},
            {"device", "test"}};
}

// One "device": its own log file, controller, settings and sync client.
struct Device {
    QTemporaryDir dir;
    QVariantMap settings;
    std::unique_ptr<Controller> controller;
    std::unique_ptr<SyncClient> sync;
    QString authCode = "pending";
    int syncs = 0, lastFromRemote = 0;

    Device() {
        controller = std::make_unique<Controller>(dir.filePath("ironlog.json"), QStringLiteral(IRONLOG_SOURCE_DIR "/data"),
                                                  QStringLiteral(IRONLOG_SOURCE_DIR "/assets/exercises/exercises.json"));
        controller->setToday(kToday);
        REQUIRE(controller->open());
        connectSync();
    }
    // A new SyncClient over the same settings = the app was closed and opened again.
    void connectSync() {
        sync = std::make_unique<SyncClient>(controller.get(), SyncClient::Storage{
            [this](const QString& k, const QVariant& fallback) { return settings.value(k, fallback); },
            [this](const QString& k, const QVariant& v) { settings.insert(k, v); }});
        sync->setTimings(50, 600000);
        QObject::connect(sync.get(), &SyncClient::authDone, [this](const QString& code, int, bool) { authCode = code; });
        QObject::connect(sync.get(), &SyncClient::synced, [this](int n, bool) { ++syncs; lastFromRemote = n; });
    }
    QString auth(bool joining, const QString& server, const QString& user, const QString& password = kPassword,
                 const QString& invite = kInvite) {
        authCode = "pending";
        if (joining) sync->join(server, invite, user, password);
        else sync->signIn(server, user, password);
        REQUIRE(waitFor([&] { return authCode != "pending"; }));
        return authCode;
    }
    bool syncNow() {
        const int before = syncs;
        sync->syncNow();
        return waitFor([&] { return syncs > before || sync->state() == SyncClient::State::Offline ||
                                    sync->state() == SyncClient::State::Error || !sync->signedIn(); });
    }
    bool settle() {   // the automatic sync after a change or a sign-in
        const int before = syncs;
        return waitFor([&] { return syncs > before; });
    }
    void addSet(const std::string& exercise, int reps) {
        controller->change("Add set", [&](Log& log) {
            StrengthSet s;
            s.date = kToday;
            s.exerciseId = exercise;
            s.reps = reps;
            s.weight = 20;
            log.sets.push_back(controller->stamped(s));
        });
    }
    int liveSets() const {
        int n = 0;
        for (const StrengthSet& s : controller->log().sets) n += !s.deleted;
        return n;
    }
};

} // namespace

TEST_CASE("Server: /version, and nothing without a token", "[server]") {
    Server server;
    const Answer v = http(server.url + "/version", "GET");
    CHECK(v.status == 200);
    CHECK(v.json.value("name").toString() == "ironlog-server");
    CHECK(v.json.value("version").toString() == QStringLiteral(IRONLOG_VERSION));

    CHECK(http(server.url + "/log", "GET").status == 401);
    CHECK(http(server.url + "/log", "PUT", {{"baseRevision", 0}, {"data", "x"}}).status == 401);
    CHECK(http(server.url + "/account", "GET").status == 401);
    CHECK(http(server.url + "/log", "GET", {}, "made-up-token").status == 401);
    CHECK(http(server.url + "/nothing-here", "GET").status == 404);
    CHECK(http(server.url + "/version", "POST", {{"a", 1}}).status == 405);
}

TEST_CASE("Server: joining needs the invite; names are unique", "[server]") {
    Server server;
    QJsonObject body = registerBody("arie");
    body["invite"] = "WRONG";
    CHECK(http(server.url + "/register", "POST", body).json.value("error").toString() == "bad_invite");
    body["invite"] = kInvite.toLower();   // codes are not case-sensitive
    const Answer ok = http(server.url + "/register", "POST", body);
    CHECK(ok.status == 201);
    CHECK(!ok.json.value("token").toString().isEmpty());
    CHECK(http(server.url + "/register", "POST", registerBody("Arie")).status == 409);        // same name, other case
    CHECK(http(server.url + "/register", "POST", registerBody("../etc")).status == 400);      // not a file-safe name
    CHECK(http(server.url + "/register", "POST", registerBody("ab")).status == 400);

    SECTION("no --invite = nobody can join") {
        Server closed(false);
        CHECK(http(closed.url + "/register", "POST", registerBody("arie")).status == 403);
        CHECK(http(closed.url + "/version", "GET").json.value("registration").toString() == "closed");
    }
}

TEST_CASE("Server: prelogin does not tell who has an account", "[server]") {
    Server server;
    REQUIRE(http(server.url + "/register", "POST", registerBody("arie")).status == 201);
    const Answer real = http(server.url + "/prelogin?user=arie", "GET");
    const Answer fake1 = http(server.url + "/prelogin?user=nobody", "GET");
    const Answer fake2 = http(server.url + "/prelogin?user=nobody", "GET");
    CHECK(real.status == 200);
    CHECK(fake1.status == 200);
    CHECK(!fake1.json.value("salt").toString().isEmpty());
    CHECK(fake1.json.value("salt") == fake2.json.value("salt"));   // stable, like a real one
    CHECK(fake1.json.value("salt") != real.json.value("salt"));
}

TEST_CASE("Server: three wrong logins, then a wait", "[server]") {
    Server server;
    const QString key = QString::fromLatin1(auth::b64(auth::randomBytes(32)));
    const QString wrong = QString::fromLatin1(auth::b64(auth::randomBytes(32)));
    REQUIRE(http(server.url + "/register", "POST", registerBody("arie", key)).status == 201);
    for (int i = 0; i < 3; ++i) {
        const Answer a = http(server.url + "/login", "POST", {{"username", "arie"}, {"loginKey", wrong}});
        CHECK(a.status == 401);
        CHECK(a.json.value("error").toString() == "wrong_login");
    }
    const Answer braked = http(server.url + "/login", "POST", {{"username", "arie"}, {"loginKey", key}});
    CHECK(braked.status == 429);          // even the right key waits now
    CHECK(braked.retryAfter > 0);
    CHECK(braked.retryAfter <= 60);
    // An unknown user answers exactly like a wrong password.
    CHECK(http(server.url + "/login", "POST", {{"username", "ghost"}, {"loginKey", wrong}}).json.value("error").toString() == "wrong_login");
}

TEST_CASE("Server: revisions, 409 on a stale write, one log per user", "[server]") {
    Server server;
    const QString a = http(server.url + "/register", "POST", registerBody("arie")).json.value("token").toString();
    const QString b = http(server.url + "/register", "POST", registerBody("partner")).json.value("token").toString();

    CHECK(http(server.url + "/log", "GET", {}, a).json.value("revision").toInt() == 0);
    CHECK(http(server.url + "/log", "PUT", {{"baseRevision", 0}, {"data", "first"}}, a).json.value("revision").toInt() == 1);
    const Answer stale = http(server.url + "/log", "PUT", {{"baseRevision", 0}, {"data", "stale"}}, a);
    CHECK(stale.status == 409);
    CHECK(stale.json.value("revision").toInt() == 1);
    CHECK(http(server.url + "/log", "PUT", {{"baseRevision", 1}, {"data", "second"}}, a).json.value("revision").toInt() == 2);
    CHECK(http(server.url + "/log", "GET", {}, a).json.value("data").toString() == "second");
    CHECK(http(server.url + "/log?have=2", "GET", {}, a).status == 204);
    CHECK(http(server.url + "/log?have=1", "GET", {}, a).status == 200);

    // The partner sees nothing of it.
    const Answer other = http(server.url + "/log", "GET", {}, b);
    CHECK(other.json.value("revision").toInt() == 0);
    CHECK(other.json.value("data").toString().isEmpty());

    SECTION("the data survives a restart") {
        server.stop();
        server.start();
        CHECK(http(server.url + "/log", "GET", {}, a).json.value("data").toString() == "second");
    }
    SECTION("signing out ends the token") {
        CHECK(http(server.url + "/logout", "POST", {}, a).status == 204);
        CHECK(http(server.url + "/log", "GET", {}, a).status == 401);
    }
}

TEST_CASE("Sync: join on one device, sign in on another, both logs become one", "[sync]") {
    Server server;
    Device phone, pc;

    // The phone already has a log (trained before joining).
    phone.controller->changeQuietly([&](Log& log) { log = makeSampleLog(kToday); });
    const int sampleSets = phone.liveSets();
    REQUIRE(sampleSets > 0);

    REQUIRE(phone.auth(true, server.url, "Arie") == "");
    REQUIRE(phone.settle());   // "what you logged so far uploads on the first sync"
    CHECK(phone.sync->state() == SyncClient::State::Synced);
    CHECK(phone.sync->username() == "arie");

    // A new PC: sign in, and the log arrives.
    REQUIRE(pc.liveSets() == 0);
    REQUIRE(pc.auth(false, server.url, "arie") == "");
    REQUIRE(pc.settle());
    CHECK(pc.liveSets() == sampleSets);
    CHECK(pc.controller->log().profile.onboarded == phone.controller->log().profile.onboarded);

    // Both add a DIFFERENT set while apart; after syncing, both have both.
    phone.addSet("boxsquat", 5);
    REQUIRE(phone.settle());
    pc.addSet("pushup", 12);
    REQUIRE(pc.settle());
    CHECK(pc.liveSets() == sampleSets + 2);
    REQUIRE(phone.syncNow());
    CHECK(phone.liveSets() == sampleSets + 2);
    CHECK(phone.lastFromRemote == 1);

    // A delete on one device reaches the other.
    const Id victim = pc.controller->log().sets.back().id;
    pc.controller->change("Delete set", [&](Log& log) {
        for (StrengthSet& s : log.sets)
            if (s.id == victim) { s.deleted = true; s.updatedAt = pc.controller->nowMs() + 1; }
    });
    REQUIRE(pc.settle());
    REQUIRE(phone.syncNow());
    CHECK(phone.liveSets() == sampleSets + 1);

    // Nothing left to say: a sync now moves nothing and uploads nothing.
    const int revision = phone.settings.value("sync/revision").toInt();
    REQUIRE(pc.syncNow());
    REQUIRE(phone.syncNow());
    CHECK(phone.settings.value("sync/revision").toInt() == revision);
    CHECK(phone.lastFromRemote == 0);

    // The server lists both devices; the phone can sign the PC out.
    phone.sync->refreshDevices();
    REQUIRE(waitFor([&] { return phone.sync->devices().size() == 2; }));
    QString pcId;
    for (const QVariantMap& d : phone.sync->devices())
        if (!d.value("current").toBool()) pcId = d.value("id").toString();
    phone.sync->revokeDevice(pcId);
    REQUIRE(waitFor([&] { return phone.sync->devices().size() == 1; }));
    bool told = false;
    QObject::connect(pc.sync.get(), &SyncClient::signedOutByServer, [&] { told = true; });
    pc.sync->syncNow();
    REQUIRE(waitFor([&] { return told; }));
    CHECK(!pc.sync->signedIn());
    CHECK(pc.liveSets() == sampleSets + 1);   // its own copy of the log stays
}

TEST_CASE("Sync: offline changes wait, then merge", "[sync]") {
    Server server;
    Device phone, pc;
    REQUIRE(phone.auth(true, server.url, "arie") == "");
    REQUIRE(phone.settle());
    REQUIRE(pc.auth(false, server.url, "arie") == "");
    REQUIRE(pc.settle());

    server.stop();
    phone.addSet("boxsquat", 5);
    REQUIRE(waitFor([&] { return phone.sync->state() == SyncClient::State::Offline; }));
    pc.addSet("pushup", 10);
    REQUIRE(waitFor([&] { return pc.sync->state() == SyncClient::State::Offline; }));
    CHECK(phone.liveSets() == 1);   // still usable, still saved here

    // The app is closed and opened again while offline: the change is not forgotten.
    phone.connectSync();
    CHECK(phone.sync->signedIn());

    server.start();
    REQUIRE(phone.syncNow());
    REQUIRE(pc.syncNow());       // the PC's upload meets a newer revision → merge
    REQUIRE(phone.syncNow());
    CHECK(pc.liveSets() == 2);
    CHECK(phone.liveSets() == 2);
    CHECK(phone.sync->state() == SyncClient::State::Synced);
}

TEST_CASE("Sync: an empty server never empties the device", "[sync]") {
    // The rollout trap (03 step 8): the server's data was lost or it is a new
    // box. The device must push its log up, not pull "nothing" down.
    Server server;
    Device phone;
    phone.controller->changeQuietly([&](Log& log) { log = makeSampleLog(kToday); });
    const int sets = phone.liveSets();
    REQUIRE(phone.auth(true, server.url, "arie") == "");
    REQUIRE(phone.settle());

    Server fresh;   // a different, empty server
    Device again;
    again.controller->changeQuietly([&](Log& log) { log = phone.controller->log(); });
    REQUIRE(again.auth(true, fresh.url, "arie") == "");
    REQUIRE(again.settle());
    CHECK(again.liveSets() == sets);
}

TEST_CASE("Sync: wrong password, bad invite, taken name, server down", "[sync]") {
    Server server;
    Device phone, other;
    CHECK(phone.auth(true, server.url, "arie", kPassword, "NOPE") == "bad_invite");
    CHECK(!phone.sync->signedIn());
    REQUIRE(phone.auth(true, server.url, "arie") == "");
    CHECK(other.auth(true, server.url, "arie") == "username_taken");
    CHECK(other.auth(false, server.url, "arie", "not the right password") == "wrong_login");
    CHECK(other.auth(false, server.url, "nobody-here") == "wrong_login");
    CHECK(other.auth(false, server.url, "arie") == "");

    Device lost;
    CHECK(lost.auth(false, QStringLiteral("http://127.0.0.1:1"), "arie") == "offline");
}

TEST_CASE("Sync: two people on one device don't mix their logs", "[sync]") {
    Server server;
    Device phone;
    REQUIRE(phone.auth(true, server.url, "arie") == "");
    REQUIRE(phone.settle());
    phone.addSet("boxsquat", 5);
    REQUIRE(phone.settle());
    phone.sync->signOut();
    CHECK(phone.liveSets() == 1);   // signing out keeps the log on the phone

    // The partner joins on the same phone: she starts with HER (empty) log.
    REQUIRE(phone.auth(true, server.url, "partner") == "");
    REQUIRE(phone.settle());
    CHECK(phone.liveSets() == 0);
    phone.addSet("pushup", 8);
    REQUIRE(phone.settle());
    phone.sync->signOut();

    // Arie signs back in: his log, not hers.
    REQUIRE(phone.auth(false, server.url, "arie") == "");
    REQUIRE(phone.settle());
    REQUIRE(phone.liveSets() == 1);
    CHECK(phone.controller->log().sets.back().exerciseId == "boxsquat");
}

TEST_CASE("Sync: the server URL is cleaned where it is typed", "[sync]") {
    CHECK(SyncClient::normalServer(" ironlog.example.com/ ") == "https://ironlog.example.com");
    CHECK(SyncClient::normalServer("https://ironlog.example.com//") == "https://ironlog.example.com");
    CHECK(SyncClient::normalServer("http://192.168.1.20:8081") == "http://192.168.1.20:8081");
    CHECK(SyncClient::normalServer("") == "");
    // the web app's link, pasted: the server is the part before the path
    CHECK(SyncClient::normalServer("https://ironlog.example.com/app/") == "https://ironlog.example.com");
    CHECK(SyncClient::normalServer("ironlog.example.com/app/index.html?x=1#top") == "https://ironlog.example.com");
    CHECK(SyncClient::normalServer("http://192.168.1.20:8081/app") == "http://192.168.1.20:8081");
}

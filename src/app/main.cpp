// main.cpp — start the app: open the data, load the QML shell.
//
// Developer options (also used by CI and for the UI-spec screenshots):
//   --data <file>        use this log file (its settings go to <file>.prefs.ini)
//   --demo               fill an empty log with 8 weeks of sample data
//   --date YYYY-MM-DD    pretend today is this day
//   --size WxH           window size (default 390x844, a phone)
//   --init <file.qml>    after start, also create this QML component (a driver
//                        script: it can `import IronLog` and call Nav / view models)
//   --screenshot <png>   save the window to a PNG and quit
//   --delay <ms>         wait this long before the screenshot (default 700)
//
// Sync: this device's account lives beside the log, in <log>.account.json
// (e.g. ironlog.account.json). Two windows with two --data files are two
// "devices" — the quickest sync test there is (docs/ROLLOUT.md Stage 1).

#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QTimer>

#include "core/SampleData.h"
#include "services/Controller.h"
#include "services/SyncService.h"
#include "vm/Prefs.h"

using namespace ironlog;

int main(int argc, char* argv[]) {
    QGuiApplication app(argc, argv);
    // Only the application name (no organization): data goes to
    // AppData/Roaming/IronLog/, not a doubled IronLog/IronLog/ (ADR-009).
    QGuiApplication::setApplicationName(QStringLiteral("IronLog"));
    QGuiApplication::setApplicationVersion(QStringLiteral(IRONLOG_VERSION));
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QCommandLineParser cli;
    cli.addHelpOption();
    cli.addVersionOption();
    cli.addOptions({
        {"data", "Log file to use.", "file"},
        {"demo", "Fill an empty log with sample data."},
        {"date", "Pretend today is this day (YYYY-MM-DD).", "date"},
        {"size", "Window size, e.g. 390x844.", "WxH"},
        {"init", "Extra QML file to create after start (driver script).", "qml"},
        {"screenshot", "Save the window to this PNG and quit.", "png"},
        {"delay", "Milliseconds to wait before the screenshot.", "ms", "700"},
    });
    cli.process(app);

    QString dataPath = cli.value("data");
    if (dataPath.isEmpty()) {
        const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QDir().mkpath(dir);
        dataPath = dir + "/ironlog.json";
    } else {
        dataPath = QFileInfo(dataPath).absoluteFilePath();
        Prefs::setFile(dataPath + ".prefs.ini");
    }

    Controller controller(dataPath, QStringLiteral(":/data"), QStringLiteral(":/assets/exercises/exercises.json"));
    if (const auto day = Date::fromIso(cli.value("date").toStdString())) controller.setToday(*day);
    if (!controller.open()) {
        qCritical("IronLog: can't read the built-in training content: %s", qPrintable(controller.notice()));
        return 2;
    }
    if (cli.isSet("demo") && controller.log().sets.empty() && controller.log().cardio.empty()) {
        controller.changeQuietly([&](Log& log) { log = makeSampleLog(controller.today()); });
    }

    // Sync (F16). Signed out, it does nothing and never touches the network.
    const QFileInfo logFile(dataPath);
    SyncService sync(&controller, logFile.dir().filePath(logFile.completeBaseName() + ".account.json"));
    if (cli.isSet("screenshot")) sync.setAutoSync(false);   // screenshots never wait on a server

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("IronLog", "Main");
    if (engine.rootObjects().isEmpty()) return 1;
    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst());

    if (cli.isSet("size") && window) {
        const QStringList wh = cli.value("size").split('x');
        if (wh.size() == 2) window->resize(wh[0].toInt(), wh[1].toInt());
    }

    if (cli.isSet("init")) {
        auto* driver = new QQmlComponent(&engine, QUrl::fromLocalFile(QFileInfo(cli.value("init")).absoluteFilePath()), &engine);
        QObject* made = driver->create(engine.rootContext());
        if (!made) {
            qCritical("IronLog: --init failed: %s", qPrintable(driver->errorString()));
            return 3;
        }
        made->setParent(&engine);
    }

    if (cli.isSet("screenshot") && window) {
        const QString png = cli.value("screenshot");
        QTimer::singleShot(cli.value("delay").toInt(), window, [window, png] {
            const bool ok = window->grabWindow().save(png);
            QCoreApplication::exit(ok ? 0 : 4);
        });
    }
    return QGuiApplication::exec();
}

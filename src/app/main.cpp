// main.cpp — start the app: open the data, load the QML shell.
//
// Developer options (also used by CI and for the UI-spec screenshots):
//   --data <file>        use this log file (its settings go to <file>.prefs.ini)
//   --demo               fill an empty log with 8 weeks of sample data
//   --date YYYY-MM-DD    pretend today is this day
//   --size WxH           window size (a phone is 390x844). Wins over the
//                        remembered size and is not remembered itself
//   --init <file.qml>    after start, also create this QML component (a driver
//                        script: it can `import IronLog` and call Nav / view models)
//   --screenshot <png>   save the window to a PNG and quit
//   --delay <ms>         wait this long before the screenshot (default 700)

#include <memory>

#include <QCommandLineParser>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QScreen>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>

#include "core/SampleData.h"
#include "services/Controller.h"
#include "services/Persist.h"
#include "vm/Prefs.h"

#ifdef Q_OS_ANDROID
#include <cstdlib>
#include <unistd.h>
#endif

using namespace ironlog;

namespace {

// The desktop window (UI spec 11, DW-7): 1200 x 800 on the first start, then
// wherever it was left. Phones and the browser size the window themselves.
#if defined(Q_OS_ANDROID) || defined(Q_OS_IOS) || defined(Q_OS_WASM)
constexpr bool kDesktopWindow = false;
#else
constexpr bool kDesktopWindow = true;
#endif
constexpr int kMinWidth = 360, kMinHeight = 560;

QRect firstStartGeometry() {
    const QScreen* screen = QGuiApplication::primaryScreen();
    const QRect area = screen ? screen->availableGeometry() : QRect(0, 0, 1280, 800);
    const QSize size(qMin(1200, area.width() * 9 / 10), qMin(800, area.height() * 9 / 10));
    return QRect(area.center() - QPoint(size.width() / 2, size.height() / 2), size);
}

// The remembered place, unless most of it is off every screen now (a monitor
// was unplugged) or it was never saved.
QRect rememberedGeometry(const QSettings& s) {
    const QRect r = s.value("window/geometry").toRect();
    if (r.width() < kMinWidth || r.height() < kMinHeight) return {};
    for (const QScreen* screen : QGuiApplication::screens()) {
        const QRect seen = screen->availableGeometry().intersected(r);
        if (seen.width() >= r.width() / 2 && seen.height() >= r.height() / 2) return r;
    }
    return {};
}

}   // namespace

int main(int argc, char* argv[]) {
    QGuiApplication app(argc, argv);
#ifdef Q_OS_ANDROID
    // After main() returns, Qt calls exit(). Android's own drawing threads are
    // still alive then, and the normal clean-up aborts under them ("pthread_mutex_lock
    // called on a destroyed mutex": a crash report on every quit). So leave at
    // once instead. Our objects are gone by then and the data is on disk.
    // (docs/ANDROID.md)
    std::atexit([] { _exit(0); });
#endif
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
        const QString dir = persist::dataDir();   // web: the folder index.html mounts (docs/WEB.md)
        QDir().mkpath(dir);
        dataPath = dir + "/ironlog.json";
        if (!persist::settingsFile().isEmpty()) Prefs::setFile(persist::settingsFile());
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

    // Same file as Prefs, so a --data run keeps its own window place.
    const QString prefsFile = cli.isSet("data") ? dataPath + ".prefs.ini" : persist::settingsFile();
    const auto windowSettings = prefsFile.isEmpty() ? std::make_unique<QSettings>()
                                                    : std::make_unique<QSettings>(prefsFile, QSettings::IniFormat);
    const bool rememberWindow = kDesktopWindow && !cli.isSet("size") && !cli.isSet("screenshot");
    bool startMaximized = false;

    QQmlApplicationEngine engine;
    if (cli.isSet("size")) {
        const QStringList wh = cli.value("size").split('x');
        if (wh.size() == 2) engine.setInitialProperties({{"width", wh[0].toInt()}, {"height", wh[1].toInt()}});
    } else if (kDesktopWindow) {
        QRect g = rememberedGeometry(*windowSettings);
        startMaximized = g.isValid() && windowSettings->value("window/maximized").toBool();
        if (!g.isValid()) g = firstStartGeometry();
        engine.setInitialProperties({{"x", g.x()}, {"y", g.y()}, {"width", g.width()}, {"height", g.height()}});
    }
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("IronLog", "Main");
    if (engine.rootObjects().isEmpty()) return 1;
    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst());

    if (kDesktopWindow && window) {
        window->setMinimumSize(QSize(kMinWidth, kMinHeight));
        if (rememberWindow) {
            // Remember the un-maximised place, so "restore" after a maximised
            // start goes back to it.
            auto* normal = new QRect(window->geometry());
            auto note = [window, normal] {
                if (window->visibility() == QWindow::Windowed) *normal = window->geometry();
            };
            QObject::connect(window, &QWindow::widthChanged, window, note);
            QObject::connect(window, &QWindow::heightChanged, window, note);
            QObject::connect(window, &QWindow::xChanged, window, note);
            QObject::connect(window, &QWindow::yChanged, window, note);
            QSettings* store = windowSettings.get();
            QObject::connect(window, &QQuickWindow::closing, window, [window, normal, store] {
                store->setValue("window/geometry", *normal);
                store->setValue("window/maximized", window->visibility() == QWindow::Maximized);
                store->sync();
            });
            if (startMaximized) window->showMaximized();
        }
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

// ironlog-server — the sync server (arc42 §7.1, docs/ROLLOUT.md).
//
//   ironlog-server [--data DIR] [--port 8081] [--bind 127.0.0.1|any|ADDRESS] [--invite CODE]
//
// On the VPS it runs under systemd behind Caddy (deploy/ironlog.service.example).
// On a PC, for a test with two app windows (ROLLOUT Stage 1), plain
// `ironlog-server --invite test` is enough.

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDir>
#include <QNetworkInterface>
#include <QStandardPaths>
#include <QTextStream>

#include "Server.h"

using ironlog::server::Server;

int main(int argc, char* argv[]) {
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("ironlog-server"));
    QCoreApplication::setApplicationVersion(QStringLiteral(IRONLOG_VERSION));

    QCommandLineParser cli;
    cli.setApplicationDescription(QStringLiteral("IronLog sync server. Run it behind Caddy; it speaks plain HTTP."));
    cli.addHelpOption();
    cli.addVersionOption();
    cli.addOptions({
        {"data", "Folder for accounts, devices and logs.", "dir"},
        {"port", "TCP port (default 8081; 0 = any free port).", "port", "8081"},
        {"bind", "127.0.0.1 (default), any, or an address. Use 'any' only on your own Wi-Fi.", "address", "127.0.0.1"},
        {"invite", "Invite code needed to join. Without it anyone who can reach the server can join.", "code"},
    });
    cli.process(app);

    Server::Options opt;
    opt.dataDir = cli.value("data");
    if (opt.dataDir.isEmpty()) opt.dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    opt.dataDir = QDir(opt.dataDir).absolutePath();
    bool portOk = false;
    const uint port = cli.value("port").toUInt(&portOk);
    if (!portOk || port > 65535) {
        QTextStream(stderr) << "ironlog-server: --port must be 0..65535\n";
        return 2;
    }
    opt.port = static_cast<quint16>(port);
    const QString bind = cli.value("bind").trimmed().toLower();
    if (bind == QLatin1String("any")) opt.bind = QHostAddress::Any;
    else if (bind == QLatin1String("localhost")) opt.bind = QHostAddress::LocalHost;
    else if (!opt.bind.setAddress(bind)) {
        QTextStream(stderr) << "ironlog-server: --bind must be 127.0.0.1, any, or an IP address\n";
        return 2;
    }
    opt.invite = cli.value("invite").trimmed();

    Server server(opt);
    QString error;
    if (!server.start(&error)) {
        QTextStream(stderr) << "ironlog-server: " << error << "\n";
        return 1;
    }

    // The banner. Tests read the first line to learn the port, so keep its shape.
    QTextStream out(stdout);
    const bool everywhere = opt.bind == QHostAddress::Any || opt.bind == QHostAddress::AnyIPv4;
    out << "IronLog server " << IRONLOG_VERSION << " listening on " << opt.bind.toString() << ":" << server.port()
        << "\n";
    out << "  data:     " << opt.dataDir << " (" << server.accountCount() << " accounts)\n";
    out << "  this PC:  http://localhost:" << server.port() << "\n";
    if (everywhere) {
        for (const QHostAddress& a : QNetworkInterface::allAddresses())
            if (a.protocol() == QAbstractSocket::IPv4Protocol && !a.isLoopback())
                out << "  Wi-Fi:    http://" << a.toString() << ":" << server.port() << "\n";
    } else {
        // Say it before somebody wonders why the phone can't connect.
        out << "  phones:   NOT reachable (bound to " << opt.bind.toString()
            << "). Behind Caddy that's right; on your own Wi-Fi pass --bind any.\n";
    }
    out << "  joining:  " << (opt.invite.isEmpty() ? "OPEN — anyone who can reach this server can join"
                                                   : "needs the invite code")
        << "\n";
    if (everywhere && opt.invite.isEmpty())
        out << "  ! Open joining on every network interface. Pass --invite <code> unless this is your own Wi-Fi.\n";
    out.flush();
    return QCoreApplication::exec();
}

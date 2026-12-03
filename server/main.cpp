// ironlog-server — accounts and one synced log per user.
//
//   ironlog-server --bind 127.0.0.1 --port 8081 --data /var/lib/ironlog --invite CODE
//
// Runs behind Caddy, which does HTTPS and is the only thing that talks to it
// (docs/rollout, arc42 §7.1). Every instance takes --bind, --port, --data and
// answers GET /version (rollout rule 5).
//
// Admin commands (run on the box; the server may stay up, restart it after):
//   ironlog-server --data DIR users            list the accounts
//   ironlog-server --data DIR passwd NAME      set a new password (asked on stdin)

#include <QCommandLineParser>
#include <QCoreApplication>
#include <QTextStream>

#include "Backend.h"
#include "HttpServer.h"
#include "services/LoginKey.h"

using namespace ironlog;
using namespace ironlog::server;

int main(int argc, char* argv[]) {
    QCoreApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("ironlog-server"));
    QCoreApplication::setApplicationVersion(QStringLiteral(IRONLOG_VERSION));
    QTextStream out(stdout), err(stderr);

    QCommandLineParser cli;
    cli.setApplicationDescription("IronLog sync server. Put it behind Caddy; never expose it directly.");
    cli.addHelpOption();
    cli.addVersionOption();
    cli.addOptions({
        {"bind", "Address to listen on: 127.0.0.1 (default), or 'any' for a test on your own Wi-Fi.", "address", "127.0.0.1"},
        {"port", "Port to listen on (default 8081).", "port", "8081"},
        {"data", "Folder for accounts and logs (default ./server-data).", "dir", "server-data"},
        {"invite", "Invite code people need to join. None = nobody can join. Also read from IRONLOG_INVITE.", "code"},
        {"allow-origin", "Testing only: let a web app served from this origin call the server (CORS).", "origin"},
    });
    cli.addPositionalArgument("command", "Optional admin command: users | passwd NAME");
    cli.process(app);

    QString invite = cli.value("invite");
    if (invite.isEmpty()) invite = qEnvironmentVariable("IRONLOG_INVITE");
    Backend backend(cli.value("data"), invite.trimmed(), QStringLiteral(IRONLOG_VERSION));
    QString error;
    if (!backend.open(&error)) {
        err << "ironlog-server: " << error << Qt::endl;
        return 2;
    }

    // ---- admin commands ----
    const QStringList args = cli.positionalArguments();
    if (!args.isEmpty()) {
        if (args[0] == "users") {
            for (const QString& name : backend.usernames()) out << name << Qt::endl;
            return 0;
        }
        if (args[0] == "passwd" && args.size() == 2) {
            err << "New password for " << args[1] << " (" << auth::kMinPasswordLength << " characters or more): " << Qt::flush;
            const QString password = QTextStream(stdin).readLine();
            if (password.size() < auth::kMinPasswordLength) {
                err << "Too short. Nothing changed." << Qt::endl;
                return 1;
            }
            if (!backend.resetPassword(args[1], password)) {
                err << "No such user (or the files can't be written). Nothing changed." << Qt::endl;
                return 1;
            }
            out << "Password changed. Every device of " << args[1] << " is signed out." << Qt::endl
                << "Restart the server now so it reads the new files: systemctl restart ironlog" << Qt::endl;
            return 0;
        }
        err << "Unknown command. See --help." << Qt::endl;
        return 1;
    }

    // ---- serve ----
    const QByteArray origin = cli.value("allow-origin").toLatin1();
    HttpServer http([&](const Request& request) {
        Response response;
        if (!origin.isEmpty() && request.method == "OPTIONS") response = Response::empty();   // CORS preflight
        else response = backend.handle(request);
        if (!origin.isEmpty()) {
            response.headers.emplaceBack("Access-Control-Allow-Origin", origin);
            response.headers.emplaceBack("Access-Control-Allow-Headers", "Authorization, Content-Type");
            response.headers.emplaceBack("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE");
            response.headers.emplaceBack("Vary", "Origin");
        }
        return response;
    });

    const QString bind = cli.value("bind");
    const QHostAddress address = bind == "any" ? QHostAddress(QHostAddress::Any) : QHostAddress(bind);
    bool portOk = false;
    const quint16 port = cli.value("port").toUShort(&portOk);
    if (address.isNull() || !portOk) {
        err << "ironlog-server: bad --bind or --port" << Qt::endl;
        return 2;
    }
    if (!http.listen(address, port)) {
        err << "ironlog-server: can't listen on " << bind << ":" << port << " — " << http.errorString() << Qt::endl;
        return 2;
    }
    // The banner says what is true, so a wrong --bind is seen at once.
    out << "ironlog-server " << IRONLOG_VERSION << " listening on " << address.toString() << ":" << http.port()
        << " · data in " << cli.value("data") << " · joining " << (invite.isEmpty() ? "closed (no --invite)" : "by invite") << Qt::endl;
    if (!address.isLoopback())
        out << "WARNING: not bound to 127.0.0.1. Fine for a test on your Wi-Fi, never on the server." << Qt::endl;
    return QCoreApplication::exec();
}

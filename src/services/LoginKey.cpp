#include "services/LoginKey.h"

#include <QFile>
#include <QMessageAuthenticationCode>
#include <QPasswordDigestor>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QSysInfo>
#include <QTextStream>
#include <QUrl>

namespace ironlog::login {

QString newSalt() {
    QByteArray raw(16, Qt::Uninitialized);
    for (int i = 0; i < raw.size(); ++i)
        raw[i] = static_cast<char>(QRandomGenerator::system()->bounded(256));
    return QString::fromLatin1(raw.toHex());
}

QString normalized(const QString& password) { return password.normalized(QString::NormalizationForm_KC); }

int length(const QString& password) {
    // QString::size() counts UTF-16 units; an emoji is 2 of them. People count characters.
    return static_cast<int>(normalized(password).toUcs4().size());
}

QString loginKey(const QString& password, const Kdf& kdf) {
    if (kdf.name != QLatin1String(kKdf) || kdf.iterations <= 0) return {};
    const QByteArray salt = QByteArray::fromHex(kdf.salt.toLatin1());
    const QByteArray master = QPasswordDigestor::deriveKeyPbkdf2(
        QCryptographicHash::Sha256, normalized(password).toUtf8(), salt, kdf.iterations, 32);
    if (master.size() != 32) return {};
    const QByteArray key =
        QMessageAuthenticationCode::hash(QByteArrayLiteral("ironlog login key v1"), master, QCryptographicHash::Sha256);
    return QString::fromLatin1(key.toHex());
}

Problem check(const QString& password, const QString& username, const QSet<QString>& leaked) {
    const int n = length(password);
    if (n < kMinPassword) return Problem::TooShort;
    if (n > kMaxPassword) return Problem::TooLong;
    const QString lower = normalized(password).toLower();
    if (leaked.contains(lower)) return Problem::Leaked;
    // "arieariearieari…" — the username repeated is the first thing an attacker tries.
    const QString user = username.trimmed().toLower();
    if (!user.isEmpty()) {
        QString compact = lower;
        compact.remove(QLatin1Char(' '));
        QString repeated;
        while (repeated.size() < compact.size()) repeated += user;
        if (repeated.startsWith(compact)) return Problem::LooksLikeUsername;
    }
    return Problem::None;
}

QSet<QString> loadLeaked(const QString& path) {
    QSet<QString> out;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return out;
    QTextStream in(&f);
    while (!in.atEnd()) {
        const QString line = in.readLine();
        if (line.isEmpty() || line.startsWith(QLatin1String("# "))) continue;
        out.insert(line);
    }
    return out;
}

QString normalizeServer(const QString& typed) {
    QString s = typed.trimmed();
    if (s.isEmpty()) return {};
    if (!s.contains(QLatin1String("://"))) s.prepend(QLatin1String("https://"));
    QUrl url(s, QUrl::StrictMode);
    if (!url.isValid() || url.host().isEmpty()) return {};
    if (url.scheme() != QLatin1String("https") && url.scheme() != QLatin1String("http")) return {};
    url.setPath(QString());          // "https://x/app/" → "https://x": the API lives at the root
    url.setQuery(QString());
    url.setFragment(QString());
    return url.toString(QUrl::StripTrailingSlash);
}

bool validUsername(const QString& username) {
    static const QRegularExpression re(QStringLiteral("^[a-z0-9][a-z0-9._-]{2,31}$"));
    return re.match(username.trimmed().toLower()).hasMatch();
}

QString deviceLabel() {
    const QString type = QSysInfo::productType();
    if (type == QLatin1String("android")) return QStringLiteral("Android phone");
    if (type == QLatin1String("ios")) return QStringLiteral("iPhone");
    const QString host = QSysInfo::machineHostName();
    const QString kind = type == QLatin1String("windows") ? QStringLiteral("Windows PC")
                         : type == QLatin1String("macos") ? QStringLiteral("Mac")
                                                          : QStringLiteral("Linux PC");
    return host.isEmpty() ? kind : QStringLiteral("%1 (%2)").arg(kind, host.left(20));
}

} // namespace ironlog::login

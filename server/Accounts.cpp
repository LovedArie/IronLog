#include "Accounts.h"

#include <QCryptographicHash>
#include <QJsonObject>
#include <QRegularExpression>

#include "JsonFile.h"

namespace ironlog::server {

bool Accounts::load(QString* error) {
    const ReadResult r = readJson(m_path);
    if (r.status == ReadStatus::Unreadable) {
        if (error) *error = QStringLiteral("%1 can't be read (%2)").arg(m_path, r.error);
        return false;
    }
    m_accounts.clear();
    const QJsonObject all = r.object.value(QStringLiteral("accounts")).toObject();
    for (auto it = all.begin(); it != all.end(); ++it) {
        const QJsonObject o = it.value().toObject();
        Account a;
        a.user = it.key();
        a.salt = o.value(QStringLiteral("salt")).toString();
        a.kdf = o.value(QStringLiteral("kdf")).toString();
        a.iterations = o.value(QStringLiteral("iterations")).toInt();
        a.keySalt = o.value(QStringLiteral("keySalt")).toString();
        a.keyHash = o.value(QStringLiteral("keyHash")).toString();
        a.created = QDateTime::fromString(o.value(QStringLiteral("created")).toString(), Qt::ISODate);
        m_accounts.insert(a.user, a);
    }
    return true;
}

bool Accounts::save() const {
    QJsonObject all;
    for (const Account& a : m_accounts) {
        all.insert(a.user, QJsonObject{
            {QStringLiteral("salt"), a.salt},
            {QStringLiteral("kdf"), a.kdf},
            {QStringLiteral("iterations"), a.iterations},
            {QStringLiteral("keySalt"), a.keySalt},
            {QStringLiteral("keyHash"), a.keyHash},
            {QStringLiteral("created"), a.created.toUTC().toString(Qt::ISODate)},
        });
    }
    return writeJson(m_path, QJsonObject{{QStringLiteral("version"), 1}, {QStringLiteral("accounts"), all}});
}

bool Accounts::validName(const QString& user) {
    static const QRegularExpression re(QStringLiteral("^[a-z0-9][a-z0-9._-]{2,31}$"));
    return re.match(user).hasMatch();
}

const Account* Accounts::find(const QString& user) const {
    const auto it = m_accounts.constFind(user);
    return it == m_accounts.cend() ? nullptr : &it.value();
}

QString Accounts::hashKey(const QString& keySaltHex, const QString& loginKeyHex) {
    QCryptographicHash h(QCryptographicHash::Sha256);
    h.addData(QByteArray::fromHex(keySaltHex.toLatin1()));
    h.addData(QByteArray::fromHex(loginKeyHex.toLatin1()));
    return QString::fromLatin1(h.result().toHex());
}

Accounts::AddResult Accounts::add(const QString& user, const QString& salt, const QString& kdf, int iterations,
                                  const QString& loginKeyHex) {
    if (m_accounts.contains(user)) return AddResult::Taken;
    Account a;
    a.user = user;
    a.salt = salt;
    a.kdf = kdf;
    a.iterations = iterations;
    a.keySalt = randomHex(16);
    a.keyHash = hashKey(a.keySalt, loginKeyHex);
    a.created = QDateTime::currentDateTimeUtc();
    m_accounts.insert(user, a);
    if (!save()) {
        m_accounts.remove(user);
        return AddResult::Failed;
    }
    return AddResult::Ok;
}

bool Accounts::check(const QString& user, const QString& loginKeyHex) const {
    const Account* a = find(user);
    // Hash even for an unknown user, so "no such user" and "wrong key" take
    // the same time (the answer is the same 401 either way).
    const QString keySalt = a ? a->keySalt : QStringLiteral("00000000000000000000000000000000");
    const QByteArray computed = hashKey(keySalt, loginKeyHex).toLatin1();
    const QByteArray stored = a ? a->keyHash.toLatin1() : QByteArray(computed.size(), 'x');
    return constantTimeEqual(computed, stored) && a != nullptr;
}

} // namespace ironlog::server

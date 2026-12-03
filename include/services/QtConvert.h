#pragma once
// QtConvert.h — small bridges between the Qt-free core and Qt types.
// Only the services and view-model layers include this.

#include <QDate>
#include <QLocale>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <vector>

#include "core/Date.h"
#include "services/LogJson.h"   // toQt(std::string), toStd(QString)

namespace ironlog {

inline QDate toQDate(Date d) { return QDate(d.year, d.month, d.day); }
inline Date fromQDate(const QDate& d) { return Date{d.year(), d.month(), d.day()}; }
inline QString isoOf(Date d) { return QString::fromStdString(d.toIso()); }
inline Date dateOf(const QString& iso, Date fallback = {}) {
    const auto d = Date::fromIso(iso.toStdString());
    return d ? *d : fallback;
}

// "Sun 22" — the short day label used all over the UI.
inline QString dayLabel(Date d) { return QLocale::c().toString(toQDate(d), QStringLiteral("ddd d")); }
// "Sun 22 Nov"
inline QString dayMonthLabel(Date d) { return QLocale::c().toString(toQDate(d), QStringLiteral("ddd d MMM")); }

inline QStringList toQt(const std::vector<std::string>& v) {
    QStringList out;
    for (const std::string& s : v) out << QString::fromStdString(s);
    return out;
}
inline std::vector<std::string> toStd(const QStringList& v) {
    std::vector<std::string> out;
    for (const QString& s : v) out.push_back(s.toStdString());
    return out;
}
inline std::vector<std::string> toStdList(const QVariantList& v) {
    std::vector<std::string> out;
    for (const QVariant& s : v) out.push_back(s.toString().toStdString());
    return out;
}

} // namespace ironlog

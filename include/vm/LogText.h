#pragma once
// LogText.h — how log records read on screen ("25 lb × 10", "35 min · 2.8 mph").
// Shared by the Log, Progress, Backup and Photo view models. Header-only.

#include <QString>
#include <cmath>

#include "core/Records.h"
#include "services/QtConvert.h"

namespace ironlog::text {

inline QString num(double v, int decimals = 1) {
    QString s = QString::number(v, 'f', decimals);
    if (s.contains('.')) {
        while (s.endsWith('0')) s.chop(1);
        if (s.endsWith('.')) s.chop(1);
    }
    return s;
}

// A weight in the user's unit: unchanged when the units match, else rounded to 0.5.
inline double inUnit(double weight, Unit from, Unit to) {
    if (from == to) return weight;
    return std::round(fromKg(toKg(weight, from), to) * 2.0) / 2.0;
}

inline QString weight(double w, Unit from, Unit user) {
    if (w <= 0.0) return QStringLiteral("body");
    return QStringLiteral("%1 %2").arg(num(inUnit(w, from, user)), toString(user));
}

// "25 lb × 10" · "body × 12" · "30 s" · "10 lb · 30 s"
inline QString set(const StrengthSet& s, Unit user) {
    if (s.timed())
        return s.weight > 0 ? QStringLiteral("%1 · %2 s").arg(weight(s.weight, s.unit, user)).arg(s.seconds)
                            : QStringLiteral("%1 s").arg(s.seconds);
    return QStringLiteral("%1 × %2").arg(weight(s.weight, s.unit, user)).arg(s.reps);
}

// Speeds follow the weight unit: lb users see mph, kg users km/h.
constexpr double kKmPerMile = 1.609344;
inline QString speedUnit(Unit user) { return user == Unit::Kg ? QStringLiteral("km/h") : QStringLiteral("mph"); }
inline double speedInUnit(double kmh, Unit user) { return user == Unit::Kg ? kmh : kmh / kKmPerMile; }
inline double speedToKmh(double v, Unit user) { return user == Unit::Kg ? v : v * kKmPerMile; }

// "35 min · 2.8 mph · 5 %" · "60 min · hard"
inline QString cardio(const CardioEntry& c, Unit user) {
    QString out = QStringLiteral("%1 min").arg(c.minutes);
    if (c.speedKmh > 0) out += QStringLiteral(" · %1 %2").arg(num(speedInUnit(c.speedKmh, user)), speedUnit(user));
    if (c.incline > 0) out += QStringLiteral(" · %1 %").arg(num(c.incline));
    if (c.zone == "intervals") out += QStringLiteral(" · intervals");
    else if (c.zone == "easy" || c.zone == "medium" || c.zone == "hard") out += " · " + toQt(c.zone);
    return out;
}

inline QString clock(int minute) {
    return QStringLiteral("%1:%2").arg(minute / 60, 2, 10, QLatin1Char('0')).arg(minute % 60, 2, 10, QLatin1Char('0'));
}

inline QString capitalized(QString s) {
    if (!s.isEmpty()) s[0] = s[0].toUpper();
    return s;
}

} // namespace ironlog::text

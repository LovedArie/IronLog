#include "vm/Prefs.h"

#include "services/Persist.h"

namespace {
QString g_file;
Prefs* g_prefs = nullptr;
}

Prefs::Prefs(QObject* parent) : QObject(parent) {
    m_settings = g_file.isEmpty() ? std::make_unique<QSettings>()
                                  : std::make_unique<QSettings>(g_file, QSettings::IniFormat);
}

void Prefs::setFile(const QString& iniPath) { g_file = iniPath; }

Prefs* Prefs::instance() {
    if (!g_prefs) g_prefs = new Prefs;
    return g_prefs;
}

Prefs* Prefs::create(QQmlEngine*, QJSEngine*) {
    QJSEngine::setObjectOwnership(instance(), QJSEngine::CppOwnership);
    return instance();
}

QVariant Prefs::get(const QString& key, const QVariant& fallback) const {
    QVariant v = m_settings->value(key, fallback);
    // INI files give strings back; keep booleans and numbers typed like the fallback.
    if (fallback.isValid() && v.typeId() != fallback.typeId()) v.convert(fallback.metaType());
    return v;
}

void Prefs::set(const QString& key, const QVariant& value) {
    if (m_settings->value(key) == value) return;
    m_settings->setValue(key, value);
    if (ironlog::persist::isWeb()) {
        m_settings->sync();   // write the INI file now, not "later"
        ironlog::persist::flush();
    }
    emit changed();
}

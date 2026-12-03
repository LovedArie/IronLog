#include "services/Persist.h"

#include <QStandardPaths>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <cstdlib>

// The page (web/index.html) owns the store: it mounts IndexedDB on /ironlog
// and puts { mounted, flush() } on Module.ironlogStore. No store (?nostore,
// or a private window without IndexedDB) → nothing to do.
EM_JS(void, ironlog_js_flush, (), {
    var store = Module["ironlogStore"];
    if (store && store.flush) store.flush();
});

// The page's folder URL, as a malloc'ed UTF-8 string.
EM_JS_DEPS(ironlog_persist, "$stringToNewUTF8");
EM_JS(char*, ironlog_js_base, (), {
    var base = "";
    try { base = new URL(".", location.href).href; } catch (e) {}
    return stringToNewUTF8(base);
});
#endif

namespace ironlog::persist {

#ifdef __EMSCRIPTEN__

bool isWeb() { return true; }
QString dataDir() { return QStringLiteral("/ironlog"); }
QString settingsFile() { return dataDir() + QStringLiteral("/prefs.ini"); }
void flush() { ironlog_js_flush(); }

QString webBase() {
    static const QString base = [] {
        char* raw = ironlog_js_base();
        const QString s = QString::fromUtf8(raw);
        std::free(raw);
        return s;
    }();
    return base;
}

#else

bool isWeb() { return false; }
QString dataDir() { return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation); }
QString settingsFile() { return {}; }
void flush() {}
QString webBase() { return {}; }

#endif

} // namespace ironlog::persist

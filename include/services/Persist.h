#pragma once
// Persist.h — where the app's files live, and how they reach real storage.
//
// On a PC or an Android phone a saved file is simply on disk. In a browser
// (Qt for WebAssembly) the file system is MEMORY ONLY: a reload forgets it.
// There, web/index.html mounts IndexedDB (the browser's database) on
// dataDir() before main() runs, and flush() copies the folder back into it.
//
// ALL the browser-specific code is in Persist.cpp. Everywhere else just
// calls these; off the web they do nothing special. Details: docs/WEB.md.

#include <QString>

namespace ironlog::persist {

// True in the web build.
bool isWeb();

// The folder for the log, backups, photos and settings.
//   desktop/Android: the system's app-data folder (ADR-009)
//   web:             "/ironlog", the folder index.html mounts on IndexedDB
QString dataDir();

// The settings (INI) file to use, or "" for the system's own place.
// Web: a file inside dataDir(), so that settings are remembered too.
QString settingsFile();

// Call after every write into dataDir(). Web: copies the folder to
// IndexedDB (it returns at once; calls made meanwhile are joined into one
// more copy). Elsewhere: nothing.
void flush();

// Web: the folder the page was served from, e.g. "https://host/app/".
// Elsewhere: "". Pictures are loaded from here, and the sync API is on the
// same origin.
QString webBase();

} // namespace ironlog::persist

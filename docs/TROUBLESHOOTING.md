# Troubleshooting Log

A symptom-indexed log of build/run problems and their fixes. When you hit an
error, **search this file for the error text** — entries are keyed on the
symptom you actually see, not on the order they happened.

> **Using this as a template for a new project?**
> Keep everything from here down to the `── LOGGED ISSUES ──` divider — that part
> is reusable. Delete the project-specific entries *below* the divider and start
> a fresh log for the new project.

---

## How to debug a build/run failure (general method)

Before reaching for a specific fix, find out **which stage failed**. A C++
program passes through three stages, each with its own failure mode and its own
class of fix. Reading the stage first stops you from fixing the wrong thing.

```
compile  →  is this one .cpp valid?        (compiler)   → "error:", "not declared"
link     →  do all the pieces connect?     (linker)     → "undefined reference"
load/run →  can it find its DLLs at start? (OS loader)  → exit 0xC0000135, no window
```

Three habits that resolved every issue in this log:

1. **Read which stage failed.** The error text tells you: a compiler `error:`, a
   linker `undefined reference`, or a launch failure with an exit code. Fix at
   the stage that actually broke.
2. **Verify with artifacts, not theories.** When unsure, look at the real files
   the build produced (generated sources, object files, the exit code) instead
   of guessing. The evidence beats confident reasoning every time.
3. **When targeted fixes keep missing, stop and research.** If two or three
   aimed fixes don't move the error, you have the cause wrong. Search the exact
   error text; read official/community sources; *then* act. One evidence-based
   fix beats six guesses.

---

## Entry format

Every logged issue uses the same four-part shape, because a stuck reader wants
the same things in the same order:

- **SYMPTOM** — the exact error or behavior, copy-pasteable (what you search for).
- **CAUSE** — why it happens (so you understand it, not just paste a fix).
- **FIX** — the precise steps that resolved it.
- **PREVENT** — how to stop it recurring (the part that makes this log compound).

### Blank template (copy this for a new entry)

```markdown
### <short symptom title>

**SYMPTOM**
<exact error text or observed behavior>

**CAUSE**
<why it happens>

**FIX**
<the steps that resolved it>

**PREVENT**
<the habit / setting / check that stops it recurring>
```

---

## ── LOGGED ISSUES (IronLog) ──

*Everything below is specific to this project. Delete it when reusing this file
as a template.*

> **Lessons pre-paid from earlier projects** — already handled in this
> codebase: every `Q_OBJECT` header listed in its CMake target; Qt modules
> added in both `find_package` and `target_link_libraries`; core code takes
> "now" as a parameter instead of reading the clock; only the application
> name is set (no doubled `IronLog/IronLog/` data folder); colours come from
> the palette, never a stylesheet + palette mix. The first four entries below
> are carried over from the Password Manager / TickTimer logs because they
> apply to any Qt app on Windows.

---

### App built fine but won't launch — exit code `-1073741515`

**SYMPTOM**
Build reaches `[100%] Built target IronLog`, but running the `.exe` from a
plain terminal opens no window and prints nothing:
```powershell
.\IronLog.exe; echo "Exit code: $LASTEXITCODE"
# Exit code: -1073741515
```
(`-1073741515` = `0xC0000135`, "a required DLL was not found".)

**CAUSE**
Qt Creator quietly puts Qt's `bin` folder on the DLL path when it launches
a program. A plain terminal doesn't, so Windows can't find `Qt6Core.dll`,
`Qt6Widgets.dll`, or the MinGW runtime DLLs, and the process dies before
`main()`. This is a deploy problem, not a build problem.

**FIX**
From the **Qt command prompt** (Start menu → "Qt 6.11.0 (MinGW 64-bit)"),
in the build folder:
```
windeployqt IronLog.exe
```

**PREVENT**
A clean build says nothing about whether the `.exe` can find its DLLs.
Run from Qt Creator during development; run `windeployqt` once per new
build folder before using a terminal or copying the app to another PC.

---

### "no Qt platform plugin could be initialized"

**SYMPTOM**
`IronLog.exe` starts, then a dialog: *"This application failed to start
because no Qt platform plugin could be initialized."* Console:
`Could not find the Qt platform plugin "windows" in ""`.

**CAUSE**
A GUI Qt app needs `platforms\qwindows.dll` in a subfolder beside the exe.
Copying DLLs by hand misses it.

**FIX**
`windeployqt IronLog.exe` (it creates `platforms\`, `styles\`, …).

**PREVENT**
Deploy with `windeployqt`, never by hand-copying DLLs. Note the test exes
(`test_core`, `test_services`) don't need this — they use no GUI.

---

### `undefined reference to vtable for <Class>` (a `Q_OBJECT` class)

**SYMPTOM**
Compiles, then the **link** fails:
`undefined reference to 'vtable for ironlog::TrainingController'` (or to
one of its signals).

**CAUSE**
`Q_OBJECT` classes need code generated by `moc`. CMake's AUTOMOC only runs
moc on headers it can see. Our headers live in `include/`, away from their
`.cpp`, so a header that isn't in the target's source list is never scanned.

**FIX**
List the header in the target, next to its `.cpp`, in `CMakeLists.txt`:
```cmake
add_library(ironlog_services STATIC
    src/services/TrainingController.cpp
    include/services/TrainingController.h   # makes AUTOMOC scan it
)
```

**PREVENT**
New `Q_OBJECT` class = add the `.h` and `.cpp` to CMake in the same edit.

---

### CMake picks the wrong compiler / can't find `Qt6Config.cmake`

**SYMPTOM**
After deleting `build/` and configuring again, CMake reports MSVC or an
MSYS2 GCC instead of Qt's MinGW, or fails with
`Could not find a package configuration file provided by "Qt6"`.

**CAUSE**
The compiler choice is stored **inside** `build/`. Delete it, and CMake falls
back to the system default, which isn't the compiler Qt was built with.

**FIX**
Configure from Qt Creator (it applies the kit), or from the Qt command
prompt with the prefix path:
```
cmake -G "MinGW Makefiles" -B build -DCMAKE_PREFIX_PATH="C:/Qt/6.11.0/mingw_64"
```

**PREVENT**
If a build breaks "for no reason" right after a clean, suspect the
toolchain before the code.

---

### `invalid use of incomplete type 'class QJsonArray'`

**SYMPTOM**
A **compile** error in a file that uses `QJsonArray` methods, e.g.
```
tests/test_services.cpp:104: error: invalid use of incomplete type 'class QJsonArray'
```

**CAUSE**
The file included `<QJsonDocument>` and `<QJsonObject>` but not
`<QJsonArray>`. Those headers only **forward-declare** `QJsonArray`
(`class QJsonArray;` — "this type exists"), which is enough to mention the
name but not to call its methods. Calling `.toArray().at(0)` needs the full
class definition.

**FIX**
Add the missing include:
```cpp
#include <QJsonArray>
```

**PREVENT**
"Incomplete type" almost always means "you saw a forward declaration, not
the real header." Include the header for **every** Qt class you call methods
on, even if it compiled in another file (that file may have got it
indirectly).

---

### Labels show `set(s)` / `PR(s)` literally instead of `1 set` / `5 sets`

**SYMPTOM**
UI text reads `17 set(s)` or `1 session(s)` — the plural marker is printed
as-is.

**CAUSE**
`tr("%n set(s)", nullptr, n)` is Qt's plural mechanism, but the *choice*
between "set" and "sets" comes from a **translation file** (`.qm`). With no
translator installed, Qt just substitutes the number and keeps the source
text, `(s)` and all.

**FIX**
Use a small helper that picks the word itself (`services/QtConvert.h`):
```cpp
countOf(n, tr("set"), tr("sets"))   // "1 set", "17 sets"
```

**PREVENT**
Only use `%n` plurals if the project ships `.ts`/`.qm` translation files
(even an English one). Otherwise pluralise in code.

---

### CI Windows job: `Failed to locate XML data for Qt version '6.11.3'`

**SYMPTOM**
The *Install Qt* step of the Windows job fails within a minute:
```
aqt list-qt windows desktop --spec 6.11.* --latest-version   ->  6.11.3
WARNING : Failed to download checksum for the file 'online/qtsdkrepository/
          windows_x86/desktop/qt6_6113/qt6_6113/Updates.xml'.
ERROR   : Failed to locate XML data for Qt version '6.11.3'.
```
The core-only and Linux jobs pass. (The `python.EXE ... EACCES` lines
around it are harmless runner noise.)

**CAUSE**
`jurplel/install-qt-action` uses **aqtinstall** to download Qt. The
wildcard `6.11.*` resolved to the newest patch (6.11.3), but aqtinstall
3.3.0 looked for its package list in a folder layout that doesn't match
where Qt publishes 6.11 builds (per-compiler folders such as
`qt6_6111/qt6_6111_mingw/`). Each aqtinstall release only knows the Qt
versions and layouts it was built for, so very new Qt versions often fail
until aqtinstall catches up.

**FIX**
Pin a version aqtinstall knows: `version: '6.8.3'` (Qt 6 LTS) in
`ci.yml` and `release.yml`. Same MinGW 13.1 compiler family as 6.11.

**PREVENT**
- Never use a wildcard Qt version in CI: `6.11.*` silently became "the
  newest patch", which is exactly the version tooling knows least.
- Pin, and bump deliberately: try `version: '6.11.x'` on a branch when
  aqtinstall releases a new version; merge only if the run is green.
- Cover the version range with different jobs: Linux = 6.4 (apt, oldest
  supported), Windows CI = 6.8 LTS, owner's PC = 6.11.

---

### CI Windows: the first test hangs for 17+ minutes (and never prints anything)

**SYMPTOM**
Windows job: Configure and Build pass, then the Test step prints
`Start 1: core` and nothing else until the job is cancelled. The hanging
test (`test_core`) doesn't even use Qt. Linux jobs pass.

**CAUSE**
The step ran in **Git Bash**, which puts Git for Windows' own folders
first on PATH. A diagnostic step proved it — the first
`libstdc++-6.dll` each shell finds:
```
Git Bash:    /ucrt64/bin/libstdc++-6.dll           <- Git's, different C runtime
PowerShell:  D:\a\IronLog\Qt\Tools\mingw1310_64\bin\libstdc++-6.dll   <- the right one
```
(The runner holds six copies in total: Git, Qt's MinGW, Qt's bin,
`C:\mingw64`, two in Strawberry Perl.) The test loaded Git's runtime,
which doesn't match the MinGW 13.1 it was compiled with; Windows showed a
"procedure entry point not found" popup — on a machine with no screen,
so it waited forever. Same family as "exit code -1073741515": a C++ exe
is only as good as the DLLs it finds at launch.

**FIX**
- Run `ctest` (and `windeployqt`, and the packaged-app smoke test) with
  `shell: pwsh`; PowerShell's PATH starts with Qt's MinGW bin from
  `GITHUB_PATH`.
- `ctest --timeout 120` and `timeout-minutes` on every job, so any future
  hang fails in minutes, not 25.

**PREVENT**
- On Windows CI, anything that RUNS a MinGW-built exe uses PowerShell.
  Git Bash is fine for scripting (`cygpath`, `gh`), not for launching.
- Every CI job and every test gets a timeout. A test that can hang will.
- When a fix "works", keep the evidence: the diagnostic step stays in
  `ci.yml` so the next DLL surprise is visible in the log.


---

### QML: text is black on a dark button — a theme colour named `onPrimary` reads as `undefined`

**SYMPTOM**
A colour token in `Theme.qml` such as `property color onPrimary` has no
effect. Text that uses it stays black. No error is printed.

**CAUSE**
In QML, any name that starts with `on` + a capital letter is a **signal
handler** (`onClicked`, `onPrimaryChanged`…). `onPrimary: "#fff"` is read
as "run this when the signal `primary` fires", not as a property.

**FIX**
Renamed the text tokens: `ink`, `inkMuted`, `inkOnPrimary`, `inkOnInverse`.

**PREVENT**
Never start a QML property name with `on`. The design tokens in the UI spec
say "on-primary"; in code they are `inkOnPrimary`.

---

### QML: `Screen is not a type` / a component named like a Qt Quick type behaves oddly

**SYMPTOM**
A file `Screen.qml` in our module: other files that use `Screen { }` fail to
load, or pick up Qt Quick's own `Screen` (the attached type with the display
size) instead of ours.

**CAUSE**
Our QML files share one module, and Qt Quick's names are imported next to
them. Two types with one name: which one wins depends on import order.

**FIX**
Renamed ours to `AppScreen`.

**PREVENT**
Never name a QML file after a Qt Quick type (`Screen`, `Flow`, `Item`,
`Text`, `Timer`, `Row`…). Base names must also be unique inside `ui-qml/`,
because the build puts every file into one flat module (`QT_RESOURCE_ALIAS`).

---

### `expected unqualified-id before 'protected'` on a member called `slots` (or `signals`, `emit`)

**SYMPTOM**
A plain C++ struct with a member `slots` or a local variable `signals`
compiles in the Qt-free core build but fails as soon as a Qt header is
included before it.

**CAUSE**
`slots`, `signals` and `emit` are **macros** in Qt (`slots` expands to
nothing, `signals` to `public`). The preprocessor rewrites our names.

**FIX**
Renamed them (`slotPatterns`, `fired`).

**PREVENT**
Don't use `slots`, `signals`, `emit`, `foreach` or `forever` as C++ names,
also not in the pure core — its headers are included by Qt code.

---

### Headless screenshot (`QT_QPA_PLATFORM=offscreen`) shows boxes but no text

**SYMPTOM**
`IronLog --screenshot x.png` under the offscreen platform on Windows: the
layout is right, every label is empty. stderr says
`QFontDatabase: Cannot find font directory …/lib/fonts`.

**CAUSE**
The offscreen platform plugin does not use the Windows font system. It looks
for font files in Qt's own `lib/fonts` folder, which is empty.

**FIX**
Point it at the system fonts: `QT_QPA_FONTDIR=C:/Windows/Fonts`. (Linux uses
fontconfig and needs nothing.)

**PREVENT**
The full command is in README → Developer options. Add
`QT_FORCE_STDERR_LOGGING=1` too: a Windows GUI program prints QML warnings
to the debugger, not the terminal, unless told otherwise.

---

### `QGuiApplication::beep` — `is not a member of 'QGuiApplication'`

**SYMPTOM**
Compile error in a QML app that never links Qt Widgets.

**CAUSE**
`beep()` belongs to `QApplication` (Widgets). A Qt Quick app uses
`QGuiApplication`, which has no sound at all.

**FIX**
`MessageBeep(MB_OK)` on Windows inside `App::beep()`; phones will play a
bundled sound through Qt Multimedia.

**PREVENT**
Before calling a `QApplication` function from the QML app, check the class
it is declared in.

---

### QML: the screen doesn't update after a change, though the binding "mentions" `App.rev`

**SYMPTOM**
`property var plan: { App.rev; return PlanVM.current() }` shows the right
data at start and never again: a swapped exercise, a dismissed offer or a
toggled chip only appears after the screen is reopened. No warning.

**CAUSE**
A binding re-runs when a property it **read** changes. The QML compiler
(qmlcachegen, on by default in `qt_add_qml_module`) removes the statement
`App.rev;` because its value is never used, so the read never happens and
nothing is tracked. Three feature slices hit this independently.

**FIX**
Use the value. `App.watch(x)` is an empty C++ function for exactly this:
```qml
property var plan: { App.watch(App.rev); return PlanVM.current() }
readonly property var offer: App.rev >= 0 ? RulesVM.currentOffer() : ({})   // also fine
```

**PREVENT**
Never write a bare `something;` in a binding to "touch" it. After any
change to a view model, drive the change from a `--init` script and
screenshot the screen that was already open.

---

### CMake says "Qt HTTP Server not found", but the package is installed

**SYMPTOM**
Configure prints `Qt HTTP Server not found: ironlog-server and test_online
are skipped`, although `qt6-httpserver-dev` (Ubuntu) or *Qt HTTP Server*
(Maintenance Tool) is installed. Without `QUIET`, CMake adds:
`Qt6HttpServer could not be found because dependency Qt6WebSockets could
not be found.`

**CAUSE**
Qt HTTP Server depends on Qt WebSockets (for its WebSocket upgrade
support), and on Ubuntu 24.04 installing `qt6-httpserver-dev` did not pull
`qt6-websockets-dev` in. Found 2026-12-03, building the server for F15.

**FIX**
Ubuntu: `apt install qt6-websockets-dev`. Qt Maintenance Tool: tick
**Qt WebSockets** next to Qt HTTP Server. CI installs both
(`modules: 'qthttpserver qtwebsockets'`).

**PREVENT**
When a Qt module "isn't found" although installed, configure once without
`QUIET`: Qt's package files say which *dependency* is missing.

---

### `QAbstractHttpServer::listen` doesn't exist / `bind()` returns `void`

**SYMPTOM**
Server code from a Qt 6.4 example fails on Qt 6.8 (`'listen' is not a
member`), or code from 6.8 fails on 6.4 (`could not convert … from 'void'
to 'bool'`).

**CAUSE**
Qt HTTP Server changed between versions: 6.4–6.5 have
`quint16 listen(address, port)` and `void bind(QTcpServer*)`; from 6.8,
`listen()` is gone and `bool bind(QTcpServer*)` needs a socket that is
already listening. Ubuntu's apt Qt (6.4) and the CI/PC Qt (6.8/6.11) both
build the server.

**FIX**
`server/Server.cpp` makes its own `QTcpServer`, calls `listen()` on it, then
`m_http.bind(tcp)` and ignores the result. That one form compiles on both.
Request headers: `QHttpServerRequest::value("Name")` exists in every version
(`headers()` changed type in 6.8).

**PREVENT**
For Qt add-on modules, check the class page **for each Qt version you
build with** (doc.qt.io/qt-6.4/…, qt-6.8/…). The core of Qt keeps its API
across 6.x; add-ons that left "tech preview" late may not.

---

### A very big sync fails with "the server isn't answering" (502)

**SYMPTOM**
Sync says *Can't sync: the server isn't answering*, the server is running,
and `journalctl -u caddy` shows `HTTP 413: http: request body too large`.

**CAUSE**
The log is over Caddy's `request_body max_size` (25 MB in
`deploy/Caddyfile.ironlog.example`). Caddy 2.6.2 logs 413 but answers the
app 502. Checked by hand 2026-12-03; ironlog-server never saw the request
and kept running.

**FIX**
Raise `max_size` in the Caddy block and `kMaxLogChars` in `server/Server.h`
together, then `systemctl reload caddy` and restart the server. A year of
training is well under 1 MB, so this means something else is wrong first:
look at the log's size and what fills it.

**PREVENT**
Watch `ls -l /var/lib/ironlog/logs/` in the backup check.

---

### Sign in to a server on your PC says "Can't reach the server"

**SYMPTOM**
`ironlog-server` runs on the PC (banner: `listening on …:8081`), the
address is typed as `localhost:8081` or `192.168.1.20:8081`, and sign in
fails with *Can't reach the server — check your connection.*

**CAUSE**
Without a scheme the app assumes `https://` (the VPS is HTTPS only), and
the server on your PC speaks plain HTTP. TickTimer had the opposite default
(it added `http://`) and got an empty redirect from Caddy instead.

**FIX**
Type the scheme for a PC server: `http://localhost:8081`. For a phone on
your Wi-Fi also start the server with `--bind any` and allow it through the
Windows firewall for **private** networks.

**PREVENT**
ROLLOUT Stages 1–2 say "type the `http://`". On the VPS you never type it:
`IRONLOG_DEFAULT_SERVER` fills the field.

---

### Linux: `ld: cannot open output file IronLog: Is a directory`

**SYMPTOM**
The app builds on Windows and Android, but on Linux the very last step,
linking `IronLog`, fails with `cannot open output file IronLog: Is a
directory`. Found by CI on 2026-12-03, the first Linux build of the QML app.

**CAUSE**
`qt_add_qml_module(IronLog URI IronLog …)` puts the module's generated
files (qmldir, type info) in a build folder named after the URI:
`build/IronLog/`. The Linux executable has no extension, so it wants the
same path. On Windows it's `IronLog.exe` and on Android `libIronLog.so`, so
nothing collided there.

**FIX**
`OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/qml/IronLog` in
`qt_add_qml_module`. The app still loads its QML from the embedded
resources (`engine.loadFromModule("IronLog", "Main")`), so nothing else
changes.

**PREVENT**
When the executable and the QML URI share a name, set `OUTPUT_DIRECTORY`.
A platform CI doesn't build is a platform nobody has built.

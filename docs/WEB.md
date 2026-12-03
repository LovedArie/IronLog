# The web app (Qt for WebAssembly)

> **What this is:** how IronLog is built for a browser, how it keeps its
> data there, and the traps. This is how an iPhone gets the app: Safari →
> *Share → Add to Home Screen* ([ADR-011](adr/ADR-011-phone-first.md)).
>
> **Read it when:** you build the web version, change `web/index.html`, or
> the web app forgets something.

**WebAssembly / wasm** = compiled code a browser can run. Qt turns the same
C++ and QML into one `.wasm` file. The app draws itself on the page; it is
not HTML.

---

## 1. Build it

You need, once:

| What | Where (this PC) |
|---|---|
| Qt 6.11.1, kit **WebAssembly (single-threaded)** | `C:\Qt\6.11.1\wasm_singlethread` |
| Qt 6.11.1, kit **MinGW 64-bit** (its tools run on the PC) | `C:\Qt\6.11.1\mingw_64` |
| emsdk with **Emscripten 4.0.7** | `C:\emsdk` |
| CMake and Ninja on `PATH` | |

Then, in a normal `cmd` or PowerShell window:

```bat
tools\build-wasm.bat
```

First build: about 7 minutes. Result: `build-wasm\serve\`, ready to copy
to the server as it is.

```
build-wasm\serve\
  index.html            the page (from web\index.html)
  IronLog.js            Emscripten's loader for the .wasm
  IronLog.wasm          the app
  qtloader.js           Qt's loader
  manifest.webmanifest  name, icons, "open without browser bars"
  icons\                192, 512, apple-touch-icon, favicon
  assets\exercises\     the 100 exercise pictures, as plain files
```

`tools\build-wasm.bat clean` deletes `build-wasm\` first. Other folders:
set `QT_WASM`, `QT_HOST` or `EMSDK_DIR` before calling.

What the script does, by hand:

```bat
call C:\emsdk\emsdk_env.bat
C:\Qt\6.11.1\wasm_singlethread\bin\qt-cmake.bat -S . -B build-wasm -G Ninja ^
    -DQT_HOST_PATH=C:/Qt/6.11.1/mingw_64 -DCMAKE_BUILD_TYPE=Release -DIRONLOG_BUILD_TESTS=OFF
cmake --build build-wasm --target IronLog
cmake -DSRC=. -DBIN=build-wasm -P tools\assemble-web.cmake
```

Changed only `web\index.html`? Run just the last line: 1 second.

## 2. Try it

```powershell
cd build-wasm\serve
python -m http.server 8099
```

Open <http://localhost:8099/>. Not `file://`: a browser only runs wasm
from a real web address.

- [ ] Boot screen, then the app.
- [ ] Tap *Look around with sample data*. **Reload.** Today is still there.
- [ ] <http://localhost:8099/?probe> shows `mounted yes · loaded yes`.

## 3. How it remembers

A browser gives the app a file system that lives **in memory only**. Close
the tab and it is gone. The browser's real storage is **IndexedDB** (a
small database every site gets). Emscripten can put a folder on top of it:
**IDBFS**. Two steps make that work, and both are easy to get wrong.

```mermaid
sequenceDiagram
    participant P as index.html
    participant DB as IndexedDB
    participant A as the app (C++)
    P->>P: download IronLog.wasm, start the runtime
    P->>DB: mount on /ironlog, then LOAD (syncfs true)
    DB-->>P: files are in /ironlog
    P->>A: only now: main()
    A->>A: Store::save writes /ironlog/ironlog.json
    A->>P: persist::flush()
    P->>DB: SAVE (syncfs false)
```

1. **Load before `main()`.** The load takes time and answers later. If
   `main()` starts first, it sees an empty folder and makes a new log.
   `index.html` wraps Qt's entry function and waits for the load.
2. **Save after every write.** Nothing copies memory to IndexedDB by
   itself. The app calls `persist::flush()` after each write.

All the browser code on the C++ side is in **one place**:
`include/services/Persist.h` + `src/services/Persist.cpp`. Off the web
these functions do nothing.

| Function | Web | Desktop / Android |
|---|---|---|
| `persist::dataDir()` | `/ironlog` | the system's app-data folder |
| `persist::settingsFile()` | `/ironlog/prefs.ini` | `""` (QSettings picks) |
| `persist::flush()` | copy the folder to IndexedDB | nothing |
| `persist::webBase()` | `https://host/app/` | `""` |

Who calls `flush()`: `Store` (save, backups, move aside, v1 copy), `Prefs`
(after each setting), `PhotoVM` (photo files), `BackupVM`.

**New code that writes a file into the data folder must call
`persist::flush()`.** If it doesn't, it works on the PC and forgets on the
iPhone.

What is in the folder: `ironlog.json`, `backups/`, `prefs.ini`,
`photos/`.

## 4. Pictures: files next to the page, not inside the .wasm

| | Inside the .wasm | Plain files (chosen) |
|---|---|---|
| Download before the app shows | 30 MB + 8.4 MB of JPEG | 30 MB |
| Over the wire (gzip) | about 19 MB | **10.8 MB** |
| Memory | all pictures, always | only the ones shown |
| A picture changes | the whole .wasm downloads again | one file |

JPEG is already compressed, so the server can't shrink it. Putting the
pictures in the .wasm would almost double every first load. (The left
column is arithmetic, not a measured build.)

How it works: the build puts only the **list of names** in the app
(`:/assets/exercises/pictures.txt`, made in the `if(EMSCRIPTEN)` block of
`CMakeLists.txt`). `App::picture()` checks the list and answers with a
URL under `persist::webBase()`. QML `Image` loads it over the network.

The clips (`.mp4`) are not copied: the web kit has no Qt Multimedia, so
nothing could play them. The app already hides clips when Multimedia is
missing.

Measured sizes (v0.6.0, Release):

| File | Raw | gzip -9 | zstd -3 | zstd -19 | brotli 9 |
|---|---|---|---|---|---|
| `IronLog.wasm` | 31,657,478 | 10,796,322 | 9,948,201 | 7,904,366 | 8,377,559 |
| `IronLog.js` | 267,236 | 61,856 | | | |
| 100 pictures | 8,385,513 | (no gain) | | | |

The server **must** compress the `.wasm` (Caddy `encode zstd gzip`). Check
that it really does: [rollout 05 §A4](rollout/05_iphone_web.md).

## 5. The page: `web/index.html`

Our own page, not Qt's default one. It does four jobs:

1. **Saved data** (§3).
2. **Boot screen.** A real progress bar (the build writes the .wasm size
   into the page, so the percent is right even when the server
   compresses). Errors are shown **on the page**, with a *Try again*
   button. An iPhone has no console.
3. **Add to Home Screen.** Manifest, icons, `display: standalone`, a
   viewport that fits a phone (`viewport-fit=cover`, no zoom), padding
   for the notch and the home bar.
4. **Debug switches**, because a phone can't show a console:

| URL | What it does |
|---|---|
| `…/app/?probe` | Draws over the app: window size, pixel ratio, safe-area insets, phone or wide layout, home-screen app or not, store mounted / loaded / files / saves / errors |
| `…/app/?nostore` | Skips the storage mount. If the app forgets the same way with and without it, the mount never happened |
| `…/app/?probe&nostore` | Both |

**Every path in the page is relative.** It works at `/`, `/app/` or
anywhere. Keep it so: no path may start with `/`.

The icons come from `python tools/make_icons.py` (needs Pillow). The PNGs
are in git; run the script only to change the icon.

## 6. Traps

| Trap | What happens | What to do |
|---|---|---|
| Wrong Emscripten version | Link errors, or a crash at start | Qt 6.11 needs **4.0.7** exactly. `emsdk install 4.0.7`, `emsdk activate 4.0.7` |
| `C:\Qt\Tools\CMake_64` is missing | Nothing: `qt-cmake.bat` falls back to the `cmake` on `PATH` | Have CMake and Ninja on `PATH` |
| Running the .bat from Git Bash (`cmd //c …`) | "emcc not found" | Use a real `cmd` or PowerShell window |
| `main()` before the load | Looks perfect, forgets on reload | Don't move the mount out of `entryFunction` in `index.html` |
| A write without `persist::flush()` | Forgets only that thing | §3 |
| `QSettings` with no file name | On the web it does not use our folder | `Prefs` gets a file from `persist::settingsFile()`. Don't create another `QSettings` |
| `QSettings` writes late | The flush copies the old file | `Prefs::set` calls `sync()` before `flush()` |
| IDBFS is not linked by default | `IDBFS is not in this build` on the page | `-lidbfs.js` and `QT_WASM_EXTRA_EXPORTED_METHODS "IDBFS"` in `CMakeLists.txt` |
| IndexedDB does not answer (private window, full disk) | A red banner; the app runs but **does not save** | By design: a late, empty load must never replace good data |
| Two tabs open | Each has its own copy in memory. The last one to save wins | Use one tab. The home-screen app is one tab |
| Safari and the home-screen app | They can keep **separate** data | Pick one. Sync joins them later |
| iOS clears sites not used for a while | Data gone after weeks unused in Safari | Home-screen apps are kept. The page also asks the browser to keep the data (`?probe` shows the answer) |
| A path that starts with `/` | Works on `localhost`, 404 under `/app/` | Relative paths only |
| `scp -r` from Windows | Icons answer 403 | Fix the modes: [rollout 05 §A2](rollout/05_iphone_web.md) |
| No service worker | The icon needs the server every time it opens | Known. Data stays safe on the phone |

## 7. What the web build can't do (yet)

- **Photo import and CSV export.** They use a file dialog and write to a
  folder. In a browser that dialog shows the app's memory file system,
  not the phone's photos. They need a browser file picker and a download.
  Not done. Not tested.
- **Clips and sounds.** No Qt Multimedia in the web kit.
- **"Show in folder".** There is no folder.
- **Threads.** The single-threaded kit was chosen so the server needs no
  special headers. Don't add `QThread` or `QtConcurrent` to shared code.
- **Waiting in a loop.** `QEventLoop::exec()`, `waitForFinished()` and
  friends do not work. Use signals.

Network (`QNetworkAccessManager`) for the sync client:

- It works, through the browser's `fetch`. Only `http(s)`. Always
  asynchronous.
- **The address must be absolute.** Build it from `persist::webBase()`:
  `QUrl(persist::webBase()).resolved(QUrl("/version"))`.
- Same origin (`/app/` and `/` on one host) → no CORS. Any other host
  needs CORS headers from that server.
- The browser owns cookies, redirects, the cache, TLS and proxies. No
  `sslErrors`, no custom certificates, no `QNetworkCookieJar` for
  `HttpOnly` cookies. Send a token in an `Authorization` header instead.
- Some headers can't be set (`User-Agent`, `Host`, `Cookie`, `Origin`).
- An `https` page can't call an `http` address.
- No `QTcpSocket`, `QUdpSocket` or `QTcpServer`. The `server/` target
  must not be built for the web.

## 8. Checked, and not checked

Checked on this PC with headless Chrome (2026-12-03, v0.6.0):

- Loads at 390×844 and 1280×800, fills the window, follows a resize.
- No message in the browser console (so no QML warning on the screens
  opened: first run, Today, You, Settings, the reward sheet).
- Sample data, the Units setting, a `Prefs` switch and a typed text are
  all still there after a reload and after the browser restarts.
- `?nostore` forgets. `?probe` shows the numbers.
- Served from a sub-folder: pictures and icons load.
- A failed download shows an error on the page.

**Not** checked — these need a real iPhone
([rollout 05 §B](rollout/05_iphone_web.md)):

- Safari itself. The on-screen keyboard. The notch padding.
- Add to Home Screen, and what the app looks like opened from the icon.
- Whether data survives days in the background.

Screenshots from that run: [Today at 390×844](screenshots/web-today-390x844.png),
[Settings after a reload, with `?probe`](screenshots/web-probe-after-reload.png).

# 01 — Prove it locally

> **What this is**: the checks you run on your own PC before anything goes
> on a server or a phone. All free, nothing to buy.
>
> **Read it when**: before [02](02_new_server.md) / [03](03_add_app_to_server.md),
> and after any big change.
>
> **Time**: ~30 minutes.

TickTimer shipped six versions without one of these runs. When the run
finally happened, it found bugs that would have cost far more on a phone.

---

## 0. Which binary are you running?

A development PC usually has **three copies** of the app, of different ages.

| Path (TickTimer names) | What it is | Changes when |
|---|---|---|
| `build-release\<app>.exe` | What you just compiled | Every build: **always current** |
| `dist\<App>\<app>.exe` | A **copy** | Only when you run the deploy script |
| `%LOCALAPPDATA%\Programs\<App>\` | A **copy** | Only when you run the installer |

The last two are copies, not links. A Start Menu shortcut opens the third.

- [ ] Open *You → Settings → About* (or run `IronLog.exe --version`). Does it show the
      version you just built?

**STOP IF** it doesn't match. You are testing the past. (This cost an hour
in TickTimer's v29.2 run, and again in Stage 0b.)

> **Design rule for every app**: show the version somewhere a user can see
> it (About box, `--version`, `GET /version`). Without that, this check is
> impossible.

---

## 1. The desktop app works

- [ ] Run the tests: `ctest --test-dir build --output-on-failure`
- [ ] Do the app's main flows by hand. If the project has a QA checklist,
      follow it top to bottom.

**STOP IF** a test fails. Fix it here, not on the server.

---

## 2. The server works on its own (if the app has one)

Test the server **before** any client talks to it. A server that works
under `curl` removes half the possible causes when a client fails later.

**On your PC (PowerShell)** — start it, bound to your PC only:

```powershell
& ".\build\$APP-server.exe" --bind 127.0.0.1 --port 8082 --data .\server-data --invite TEST-1234
```

(Adjust the path to wherever your build puts the server.)

Then, in a second window, test one endpoint at a time:

```powershell
curl.exe -s http://127.0.0.1:8082/version
```

> **Why `curl.exe` and not `curl`**: in Windows PowerShell 5, `curl` is a
> different command (`Invoke-WebRequest`). `curl.exe` is the real curl.

- [ ] `/version` answers with JSON.
- [ ] Every endpoint answers with the HTTP code you expect (200, 201, 400,
      401, 409…). The code **is** the API; clients read the number.
- [ ] The data file on disk looks right. Open it.

**Testing from a phone on your Wi-Fi?** Bind to all interfaces **for that
test only**: `--bind any` (or `0.0.0.0`). Read the startup banner: it
should say which address it is listening on. Never use this on the server.

**STOP IF** an endpoint returns the wrong code. The client can't fix that.

---

## 3. The web build runs and REMEMBERS (if the app has one)

Qt for WebAssembly mounts a **memory-only** filesystem by default: the app
looks perfect and forgets everything on reload. Your `index.html` must mount
**IndexedDB** (the browser's database) over it.

**On your PC** — build, then serve the folder:

```powershell
cd build-wasm\serve
python -m http.server 8099
```

Open <http://localhost:8099/> in Chrome or Edge. (A `file://` open won't
work: WebAssembly needs a real HTTP origin.)

- [ ] It loads: boot screen, then the app.
- [ ] **Change something, then RELOAD the page. Is it still there?**

**STOP IF** it forgets after a reload. Open the console (F12), copy what it
says. Nothing after this matters until it remembers.

> Logging in **can** be tried here with IronLog: start the server with
> `--allow-origin http://localhost:8099` (testing only), and type
> `http://127.0.0.1:8082` in the app's **Server** row. On the real server
> the web app and the API share one origin and need none of this
> ([05](05_iphone_web.md)).

---

## 4. Offline start works (if the app syncs)

A phone is often away from the server. The app must still open.

- [ ] Log in with "Remember this device". Close the app.
- [ ] Reopen it: it goes **straight in**, no password.
- [ ] **Stop the server.** Reopen the app. It should offer to work offline,
      with your data there.
- [ ] Change something offline. Start the server again. The change should
      sync by itself within a minute or so.

**STOP IF** the app won't open with the server down. On a phone that means
"unusable away from home".

---

## Done?

All boxes ticked, no STOP IF hit → go to [02](02_new_server.md) (new box)
or [03](03_add_app_to_server.md) (box exists).

## Sources

- Your TickTimer repo: `docs/ROLLOUT.md` "Which exe", Stage 0a–0c,
  Stage 1; `docs/WEB.md` "Trying it locally".
- Your QuickSketch guide: `docs/How_to/SERVER_GUIDE.local.md` §6 (test the
  server alone with `curl` first).

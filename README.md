# IronLog

[![CI](https://github.com/LovedArie/IronLog/actions/workflows/ci.yml/badge.svg)](https://github.com/LovedArie/IronLog/actions/workflows/ci.yml)

IronLog is a **phone-first training coach** in C++17 and Qt 6 (Qt Quick / QML).
It builds today's workout from your time, place and equipment, walks you
through it set by set, and keeps everything inside the limits of a sore knee
or shoulder. The training log is one JSON file on your device; sign in and your phone and
your PC share it through your own small server.

> **Start here:** [Vision](docs/01_Vision.md) (what and why) →
> [UI spec](docs/ui-spec/README.md) (every screen) →
> [BACKLOG](docs/BACKLOG.md) (what's next) → [DEVELOPING](docs/DEVELOPING.md) (how we work).

| Today | Plan | Session | You |
|---|---|---|---|
| ![Today](docs/screenshots/today.png) | ![Plan](docs/screenshots/plan.png) | ![Session](docs/screenshots/session.png) | ![You](docs/screenshots/you.png) |

---

## What it does

| Area | What you get |
|---|---|
| **Train now** | Four questions (time, situation, place, what's nearby) → a plan with a reason on every line. *Same as last time* starts in three taps. Swap any exercise; the options are only ones your body and your equipment allow. |
| **Guided session** | One exercise at a time: log a set with one tap, rest timer, hold timer, PR badge, how-to picture and muscle diagram. Minimise it and it stays one tap away. |
| **Body limitations** | Seven joints, four stages each. A stage decides which exercises may appear at all. Pain 0–10 after a session and the next morning moves things down, holds, or drops an exercise for two weeks. Red flags stop everything for that joint until a professional clears it. |
| **Daily stretch** | Morning routine and add-ons with a per-side timer and pictures, a weekly reach test, a cool-down picked from what you haven't stretched this week. |
| **Coach+** | A treadmill program built from a talk test (one change per step), goal tests every 4 weeks, "ready for…" offers from rules kept as data, prehab blocks for your joint and your sport. |
| **Game (optional)** | Eight skills level up from what you log and fade slowly when ignored; a weekly quest, rest tokens, a streak, your own reward, pauses for exams or illness. Nothing is stored: every number is worked out from the log. Switch it off and the same data shows as plain progress. |
| **Log and progress** | Edit or delete anything, with undo and redo. e1RM charts *(e1RM = estimated one-rep max)*, PRs, weekly sets per muscle against your program, weight and waist with a trend line, progress photos. |
| **Your data** | Atomic saves, seven daily backups, restore, CSV export as a zip. An unreadable file is moved aside, never overwritten. A v0.1 log is migrated and a copy is kept. |
| **Sync** *(branch `online`)* | Join with an invite or sign in; phone and PC keep one log through `ironlog-server` on your VPS. Records merge by id, so two devices logging offline never conflict; undo and deletes travel too. The password never leaves the device. Works fully without an account. |

Dark theme, kg or lb, reduce motion, man or woman exercise pictures: Settings.

### Not built yet

| Missing | Why | Backlog |
|---|---|---|
| Sync on a real phone and on the VPS | Built and tested against the real server (branch `online`), but not yet run on a phone or deployed. Steps: [ROLLOUT](docs/ROLLOUT.md). | I4, I5 |
| Photo sync, encryption and recovery code | Photos stay on the device they were taken on, behind a cover (not a lock). A forgotten password needs the server admin. | F21 |
| Camera capture | Qt Multimedia is not part of the build. Photos are imported from a file. | F21 |
| Exercise clips | Shown only when Qt Multimedia is installed; otherwise the still picture. | F23 |
| Android on a phone; the web build for iPhone | CI builds the Android APK (unsigned); nobody has run it on a phone yet. The web build isn't started. | I4, I7 |

---

## Build and run

Needs **Qt 6.5 or newer** with Qt Quick (tested with 6.11 MinGW), CMake 3.21+
and a C++17 compiler.

### Qt Creator (Windows — the usual way)

1. *File → Open File or Project…* → pick `CMakeLists.txt`.
2. Choose your kit (e.g. **Desktop Qt 6.11 MinGW 64-bit**).
3. Make sure the target selector (bottom-left, above ▶) says **IronLog**. Press ▶.

The first start opens the first-run questions. *Look around with sample data*
on the welcome step (or Settings → Load sample data) fills the app with
8 weeks of training.

### Command line

```bash
# Windows: run these in the "Qt 6.11 (MinGW 64-bit)" prompt
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH="C:/Qt/6.11.1/mingw_64"
# Linux: cmake -S . -B build -DCMAKE_PREFIX_PATH=~/Qt/6.8.3/gcc_64
cmake --build build
./build/IronLog            # Windows: build\IronLog.exe
```

> **Windows:** running the `.exe` from a plain terminal may exit instantly with
> code `-1073741515` (missing Qt DLLs). Run
> `windeployqt --qmldir ui-qml IronLog.exe` once from the **Qt command
> prompt**. See [docs/TROUBLESHOOTING.md](docs/TROUBLESHOOTING.md).

### The sync server

`ironlog-server` builds when the **Qt HTTP Server** and **Qt WebSockets**
modules are installed (Maintenance Tool → Additional Libraries; Ubuntu:
`qt6-httpserver-dev qt6-websockets-dev`). Otherwise CMake skips it and says so.

```bash
ironlog-server --invite test                     # 127.0.0.1:8081, data in your app-data folder
IronLog --data phone.json & IronLog --data pc.json   # two "devices": join in one, sign in in the other
```

Everything about running it for real: [docs/ROLLOUT.md](docs/ROLLOUT.md).

### Core only — no Qt needed

All training rules are pure C++17. You can build and test them anywhere:

```bash
cmake -S . -B build-core -DIRONLOG_BUILD_APP=OFF -DIRONLOG_BUILD_SERVER=OFF
cmake --build build-core
ctest --test-dir build-core --output-on-failure
```

---

## Run the tests

```bash
ctest --test-dir build --output-on-failure
```

| Test exe | Covers | Needs Qt? |
|---|---|---|
| `test_core` | Dates, stats and PRs, body limitations and pain rules, planner (with a random test that a plan never breaks a limitation), session review, stretching, prehab, cardio program, gates and triggers, game rules, CSV, sync merge | No |
| `test_services` | Save and load, v1 migration, broken files, backups, the content in `data/` loads, zip export, every edit stamped and undo as a new edit, the login key (checked against Python) and password rules | Qt Core only |
| `test_online` | Starts the real `ironlog-server` and syncs two devices: union, 409 retry, delete and undo travel, login brake, invites, one account per device, sample data stays home, remote sign-out, a new empty server, a restart, a newer app's log left alone | Qt + Qt HTTP Server (skipped without it) |

The screens are checked by headless screenshots (below), not by unit tests.

---

## Where your data lives

One JSON file, saved after every change:

| OS | Path |
|---|---|
| Windows | `C:\Users\<you>\AppData\Roaming\IronLog\ironlog.json` |
| Linux | `~/.local/share/IronLog/ironlog.json` |
| macOS | `~/Library/Application Support/IronLog/ironlog.json` |

Settings shows the exact path. Daily backups are in `backups/` beside it,
imported photos in `photos/`.

### Developer options

```bash
IronLog --data test.json --demo                    # separate file, filled with sample data
IronLog --data test.json --demo --date 2026-11-23 --size 390x844 --screenshot today.png
IronLog --data test.json --demo --init driver.qml --screenshot plan.png --delay 1200
```

`--screenshot` saves the window to a PNG and quits. `--init` loads one extra
QML file after start: a driver that opens the screen you want.

```qml
import QtQuick
import IronLog
QtObject { Component.onCompleted: Nav.open("Settings") }
```

Headless (CI, or no window wanted): set `QT_QPA_PLATFORM=offscreen`; on
Windows also `QT_QPA_FONTDIR=C:/Windows/Fonts`, and
`QT_FORCE_STDERR_LOGGING=1` to see QML warnings in the terminal.
`Nav.open("Gallery")` shows every shared component.

---

## Project layout

```
IronLog/
├── .github/workflows/      ci.yml (every push, every pull request; incl. an Android APK build) · release.yml (version tag or Release button)
├── CMakeLists.txt          core library, services library, the app, the server, three test programs
├── include/                headers
│   ├── core/               pure C++17: Records, Catalog, Stats, Body, Program, Planner, Review,
│   │                       Stretching, Prehab, Cardio, Rules, Game, Csv, Sync, SampleData, Date
│   ├── services/           Qt Core: Controller (the one write path, undo), Store, LogJson,
│   │                       Programs, Ladders, CoachData, RuleBook, Exporter, ZipWriter,
│   │                       LoginKey, SyncClient (wire), SyncService (when and what to sync)
│   ├── vm/                 QML singletons: App, Prefs, TodayVM, PlanVM, SessionVM, BodyVM, StretchVM,
│   │                       CoachVM, CardioVM, RulesVM, GameVM, LogVM, ProgressVM, PhotoVM, BackupVM, ProfileVM,
│   │                       AccountVM
│   └── catch.hpp           Catch2 v2 single header (test framework)
├── src/                    sources, same folders, plus app/main.cpp
├── server/                 ironlog-server (Qt HTTP Server): accounts, devices, one log blob per user
├── deploy/                 systemd units, the Caddy block, the backup script — for the VPS
├── ui-qml/                 Main.qml (shell) · tabs/ · screens/ · sheets/ · components/ · singletons/ (Theme, Nav)
├── data/                   training content as JSON: exercises, stretches, programs/, ladders/,
│                           sports/, prehab, rules/ — change the coaching without touching C++;
│                           common-passwords.txt (the leaked-password check)
├── tests/                  core/, services/, online/ (starts the real server, syncs two devices)
├── diagrams/               PlantUML sources + rendered/ PNGs
├── assets/exercises/       exercise pictures (how-to + muscles), clips/, exercises.json, CREDITS
├── assets/game/            body map outlines and colour key
├── tools/                  Python: make_clips.py, make_bodymap.py, make_ladders.py, make_password_list.py;
│                           spec-shots/ (screens screenshotted against a real server, in CI)
├── docs/                   UP artifacts 01–08, arc42, adr/, ui-spec/, BACKLOG, DEVELOPING, RELEASING,
│                           TROUBLESHOOTING, research/, archive/
├── prototypes/             throwaway experiments (ui-prototype/: the clickable phone UI the app was built from)
└── question-bank.md        self-review Q&A for this project
```

---

## Key design choices

Details and reasoning: **[docs/adr/](docs/adr/README.md)** — one record per decision (summary in [arc42](docs/arc42.md) §9).

1. **Layers, arrows point down.** `ui-qml → vm → services → core`. The core
   has no Qt at all and never reads the clock (`today` is a parameter), so
   every rule is a fast, repeatable test.
2. **One controller for every change.** Screens never edit data. They call a
   view model, which calls `Controller::change()`: it applies the edit, saves,
   records an undo step, then emits `logChanged()`.
3. **Safety filters run first.** The planner asks `body::fits()` before it
   scores anything, and the same filter guards swaps and prehab blocks.
4. **Derived, not stored.** Levels, streaks, PRs, the current stage of a
   joint: all worked out from the log each time (ADR-014). Two devices with
   the same log always agree.
5. **Coaching as data.** Exercises, programs, stage ladders, gates and
   triggers live in `data/*.json`.
6. **Never lose data.** `QSaveFile` writes atomically. An unreadable file is
   renamed to `ironlog.json.unreadable-<time>` before anything new is saved.
   Deleting sets a tombstone, so undo and sync can see it.
7. **Sync merges, never adopts** (ADR-034). The server's copy is merged in
   by record id; an empty or new server can't empty a device. Every edit —
   undo and restore included — gets a newer stamp in one place
   (`Controller` → `sync::stampChanges`), so it wins on the other device.
8. **The server knows nothing about training.** It stores each user's log as
   an opaque string with a revision number, behind Caddy on 127.0.0.1:8081,
   on the same box as TickTimer (ADR-016, ADR-017).

---

## Gotchas already handled

- QML property names never start with `on` (QML reads that as a signal
  handler); no QML file is named after a Qt Quick type; no C++ name is
  `slots`, `signals` or `emit`.
- A binding that must re-run when the log changes *uses* the revision:
  `{ App.watch(App.rev); return … }`. A bare `App.rev;` is dropped by the QML
  compiler.
- Timers store end times, not counters, so a rest timer survives a
  minimised session or a sleeping screen.
- Only the application name is set (no organization) → data goes to
  `AppData/Roaming/IronLog/`, not a doubled `IronLog/IronLog/`.
- All of these, with symptoms: [docs/TROUBLESHOOTING.md](docs/TROUBLESHOOTING.md).

---

## Docs

| File | What it answers |
|---|---|
| [01_Vision](docs/01_Vision.md) | What is this and why? |
| [02_UseCaseModel](docs/02_UseCaseModel.md) | What can a user do? |
| [03_SupplementarySpecification](docs/03_SupplementarySpecification.md) | Quality rules (saving, speed, platforms) |
| [04_Glossary](docs/04_Glossary.md) | What do e1RM, weekly sets, PR, QML, VPS mean here? |
| [05_RiskList](docs/05_RiskList.md) | What could go wrong? |
| [06_IterationPlan](docs/06_IterationPlan.md) | What's done, what's next |
| [07_PhasePlan](docs/07_PhasePlan.md) | Rough roadmap |
| [08_DevelopmentCase](docs/08_DevelopmentCase.md) | Which artifacts and practices this project uses |
| [arc42](docs/arc42.md) | Architecture: context, building blocks, deployment, concepts, decisions |
| [adr/](docs/adr/README.md) | One record per architecture decision (ADR-001 …) |
| [BACKLOG](docs/BACKLOG.md) | What's next, ranked, with milestones v0.2–v0.6 |
| [research/](docs/research/) | Feature research rounds 1–2 ([1](docs/research/feature-research.md), [2](docs/research/feature-research-2.md)) and [UI research](docs/research/ui-research.md) |
| [DEVELOPING](docs/DEVELOPING.md) | Our git workflow; running on Windows, Android, iPhone |
| [ROLLOUT](docs/ROLLOUT.md) | **Start here for sync**: PC → two windows → phone → VPS → partner, with STOP IFs |
| [ANDROID](docs/ANDROID.md) | Android kit, OpenSSL, signing key, install, publish |
| [RELEASING](docs/RELEASING.md) | CI/CD pipelines and the release routine |
| [TROUBLESHOOTING](docs/TROUBLESHOOTING.md) | Symptom → cause → fix |
| [reviews/](docs/reviews/README.md) | Doc review findings with sources, and the doc rules checklist |
| [assets/exercises](assets/exercises/README.md) | Exercise pictures and clips, and how to make more |
| [ui-spec/](docs/ui-spec/README.md) | **UI specification**: every screen, its layout, actions, states and rules, with screenshots |
| [prototypes/](prototypes/README.md) | Throwaway experiments (clickable 4-tab phone UI) |
| [question-bank.md](question-bank.md) | Self-review questions with answers |

---

## License

Personal portfolio project. Pick a license before publishing (MIT is a common
choice). Catch2 (`include/catch.hpp`) is under the Boost Software License 1.0.

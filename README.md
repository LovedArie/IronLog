# IronLog

[![CI](https://github.com/LovedArie/IronLog/actions/workflows/ci.yml/badge.svg)](https://github.com/LovedArie/IronLog/actions/workflows/ci.yml)

IronLog is a **phone-first training coach** in C++17 and Qt 6 (Qt Quick / QML).
It builds today's workout from your time, place and equipment, walks you
through it set by set, and keeps everything inside the limits of a sore knee
or shoulder. The training log is one JSON file on your device.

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

| **Sync, per user** | Join with an invite code, sign in on your PC, your Android phone and your iPhone (web app). Each user has their own log on the server. Offline changes wait and merge by record: no conflict screen. The password never leaves the device. |

Dark theme, kg or lb, reduce motion, man or woman exercise pictures: Settings.

### Where it runs

| Device | How | Built and run here? |
|---|---|---|
| Windows PC | `IronLog.exe` (zip with its Qt DLLs) | ✅ |
| Android phone | Signed APK, installed from a link ([ANDROID](docs/ANDROID.md)) | ✅ built; run on an emulator, not yet on a real phone |
| iPhone, any browser | Web app, *Add to Home Screen* ([WEB](docs/WEB.md)) | ✅ built; run in desktop Chrome, not yet in Safari |
| The server | `ironlog-server` behind Caddy on a small Linux box ([rollout](docs/rollout/README.md)) | ✅ built and tested; rehearsed in a container, **not yet on a real box** |

Putting it on your server and phones is a runbook: [docs/rollout](docs/rollout/README.md).

### Not built yet

| Missing | Why | Backlog |
|---|---|---|
| The server on a real box, with your domain | Needs you: a VPS, a domain, an afternoon with [docs/rollout](docs/rollout/README.md). | I5, I6 |
| Photo sync, photo encryption, recovery code | Photos stay on the device that took them. The log syncs; the pictures don't. | F21, ADR-020 |
| Change password in the app | The server can do it (`POST /password`); there is no screen. Forgot it: the admin runs `ironlog-server passwd`. | F15 |
| Camera capture | Qt Multimedia is not part of the build. Photos are imported from a file. | F21 |
| Exercise clips | Shown only when Qt Multimedia is installed; otherwise the still picture. | F23 |
| A real phone in hand | Android ran on an emulator, the web app in desktop Chrome. Touch keyboard, Safari and *Add to Home Screen* are unchecked. Photo import and CSV export don't work in the web app yet. | I4, I7 |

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

### Core only — no Qt needed

All training rules are pure C++17. You can build and test them anywhere:

```bash
cmake -S . -B build-core -DIRONLOG_BUILD_APP=OFF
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
| `test_services` | Save and load, v1 migration, broken files, backups, the content in `data/` loads, zip export, the password stretch against published vectors | Qt Core only |
| `test_sync_live` | Starts a real `ironlog-server` on a free port: invite, login brake, revisions and 409, two devices merging, offline then back, sign-out, two users on one phone | Qt Core + Network |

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
IronLog --data test.json --demo --date 2026-11-23 --size 390x844 --screenshot today.png   # a phone; 1440x900 = a PC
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
├── .github/workflows/      ci.yml (every push to main, every pull request) · release.yml (version tag or Release button)
├── CMakeLists.txt          core library, services library, the app, two test programs
├── include/                headers
│   ├── core/               pure C++17: Records, Catalog, Stats, Body, Program, Planner, Review,
│   │                       Stretching, Prehab, Cardio, Rules, Game, Csv, Sync, SampleData, Date
│   ├── services/           Qt Core: Controller (the one write path, undo), Store, LogJson,
│   │                       Programs, Ladders, CoachData, RuleBook, Exporter, ZipWriter
│   ├── vm/                 QML singletons: App, Prefs, TodayVM, PlanVM, SessionVM, BodyVM, StretchVM,
│   │                       CoachVM, CardioVM, RulesVM, GameVM, LogVM, ProgressVM, PhotoVM, BackupVM, ProfileVM
│   └── catch.hpp           Catch2 v2 single header (test framework)
├── src/                    sources, same folders, plus app/main.cpp
├── ui-qml/                 Main.qml (shell) · tabs/ · screens/ · sheets/ · components/ · singletons/ (Theme, Nav)
├── data/                   training content as JSON: exercises, stretches, programs/, ladders/,
│                           sports/, prehab, rules/ — change the coaching without touching C++
├── tests/                  core/test_*.cpp, services/test_*.cpp
├── diagrams/               PlantUML sources + rendered/ PNGs
├── assets/exercises/       exercise pictures (how-to + muscles), clips/, exercises.json, CREDITS
├── assets/game/            body map outlines and colour key
├── tools/                  Python: make_clips.py, make_bodymap.py, make_ladders.py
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
   Deleting sets a tombstone, so undo and (later) sync can see it.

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
| [research/](docs/research/) | Feature research rounds 1–2 ([1](docs/research/feature-research.md), [2](docs/research/feature-research-2.md)) and [UI research](docs/research/ui-research.md); [proper exercise form](docs/research/exercise-form.md) and [what each exercise should feel like](docs/research/exercise-sensations.md) |
| [DEVELOPING](docs/DEVELOPING.md) | Our git workflow; running on Windows, Android, iPhone |
| [ANDROID](docs/ANDROID.md) | Building the Android APK: tools, commands, signing, traps |
| [WEB](docs/WEB.md) | Building the web app (iPhone): how it remembers, traps |
| [rollout/](docs/rollout/README.md) | Runbook: server, Android, iPhone, every release |
| [deploy/](deploy/README.md) | The files the runbook copies onto the server |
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

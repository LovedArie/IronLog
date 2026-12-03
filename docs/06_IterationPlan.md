# 06 — Iteration Plan

> **What this is**: The current and next iteration only — not the whole
> project. Rank work by **risk**, **coverage**, and **criticality**.
> (Larman, Ch. 2; Ch. 4 §4.3; Ch. 8 §8.3.) The full queue lives in
> [BACKLOG.md](BACKLOG.md).

---

## Iteration 1 — v0.1.0, 2026-11-23 ✅ done

**Goal**: A working training log with PRs, weekly volume, and progress
chart, on a tested three-layer architecture.

**Shipped**: UC-01 to UC-07; pure C++ core + Catch2 tests; JSON persistence
with atomic save and corrupt-file handling; PlantUML diagrams; headless
screenshot mode.

**Definition of done (met)**: `test_core` (18 cases) and `test_services`
(11 cases) pass; zero warnings with `-Wall -Wextra -Wpedantic`; docs match code.

**Risks attacked**: R-01 data loss, R-02 wrong stats, R-05 toolchain.

**Then**: planning session (same day) → Vision v2, `arc42.md`, `BACKLOG.md`,
feature research.

---

## Iteration 2 — v0.2 Foundation (in progress)

**Goal**: CI is done. Next: settle the data format once, and prove
QML runs on the owner's Android phone and in a browser — before any
v0.3 feature is built on top.

**Backlog items, in order**: I1 ✅ → I2 ✅ → I3 ✅ → I4 → F1 → F2 → F3 → F4

| Id | Item | Size |
|---|---|---|
| I1 | GitHub repo + v0.1.0 tag 👤 — ✅ 2026-11-23, `LovedArie/IronLog` | S |
| I2 | CI: Linux core-only, Linux + Qt 6.4, Windows MinGW + Qt 6.8 LTS — ✅ 2026-11-23, green | M |
| I3 | CD: Windows zip → GitHub Release (tag or button) — ✅ 2026-11-23, v0.1.0 published | M |
| I4 | QML spike → Android APK + WASM page on the owner's phone 👤 | M |
| F1 | Schema v2 + migration | L |
| F2 | Catalog v2 + owner's home-kit exercises | M |
| F3 | Edit a set + undo/redo | M |
| F4 | Rotating backups + CSV export | S |

**Also done (not planned):**

- UI research → design system (ADR-023) + clickable prototype (`prototypes/ui-prototype/`)
- Game rules v2 and optional game mode (ADR-021, ADR-022)
- Exercise pictures: code-drawn idea rejected (ADR-024); ChatGPT pictures accepted (ADR-025) — 32 images + 17 clips, half of F23

**Definition of done**:
- CI is green on all three jobs for the final commit.
- A v1 file migrates to v2 with no lost sets (test with the sample log).
- The spike's result is written into [ADR-012](adr/ADR-012-qml-ui.md) (accept or reject QML).
- Tag `v0.2.0` produces a GitHub Release with the Windows zip automatically.
- Docs, diagrams and `question-bank.md` updated.

**Risks attacked**: R-13 (QML/Android/WASM), R-04 (stable ids), R-03
(secondary muscles), R-07 (scope — by finishing a small milestone).

**Estimated duration**: 2–3 weeks at student pace (low precision, Larman Ch. 4 §4.1).

---

## Iteration 3 — Online, branch `online` (built 2026-12-03; field run next)

**Goal**: the owner's Windows PC and Android phone share one log through
the VPS that already runs TickTimer.

**Built** (tested against the real server, not yet on a phone or the VPS):
F15 `ironlog-server`, F16 sync client + AC-1/2/3, F17 join with an invite,
I5 deploy files, CI builds the Android APK (part of I4). Decisions:
ADR-016 accepted, ADR-033, ADR-034.

**Definition of done** — [ROLLOUT.md](ROLLOUT.md) Stages 0–4 ticked:
- The app passes the owner's own run on the PC (Stage 0).
- Two windows, one log, by hand (Stage 1).
- The signed APK runs on the owner's phone and syncs over Wi-Fi (Stage 2).
- `ironlog.<domain>` answers; port 8081 doesn't; TickTimer still does (Stage 3).
- Phone and PC show the same week through the VPS (Stage 4).

**Risks attacked**: R-14 (sync loses data), R-13 (Android), R-17
(QHttpServer), R-25 (shared VPS).

---

## Sources

- Larman, *Applying UML and Patterns* (3rd ed.), Ch. 2, Ch. 4 §4.1, §4.3, Ch. 8 §8.3.

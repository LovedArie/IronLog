# 04 Daily stretch

> **What this is**: the guided stretch player and the weekly reach test
> (F24, ADR-028). **Read it when** you build `StretchPlayer.qml`. Back to
> the [UI spec index](README.md).

---

## ST-1 Stretch player

| Ready | Holding | Switch sides | Rep-based |
|---|---|---|---|
| <img src="img/stretch-ready.png" width="170" alt="Ready: neck side tilt picture, ring 0:30, Start"> | <img src="img/stretch-hold.png" width="170" alt="Holding: ring 0:28, Right side, Pause"> | <img src="img/stretch-switch.png" width="170" alt="Switch: ring shows 5, Switch to Left side"> | <img src="img/stretch-reps.png" width="170" alt="Cat-cow picture: 8 to 10 slow rounds, Done"> |

| | |
|---|---|
| **Job** | Hands-free stretching with a timer per side |
| **Opens from** | Today → Morning stretch / Add-on stretches → Start |
| **Backlog · UC** | F24 · UC-29 |
| **Prototype** | ✅ |

**Layout, top to bottom**

1. **Top bar**: ✕ stop · routine name · "3 of 12".
2. Progress bar (stretches done / total).
3. **Stretch card**: the stretch's **picture** (3:2, the man or the woman
   per Settings → Look; none for the sleeper stretch) · body area (overline)
   · **TIGHT SPOT** badge if marked · name (title) · one-line how.

   <img src="img/stretch-man-woman.png" width="360" alt="The towel stretch in the stretch player, man on the left, woman on the right: same pose, same card">
4. **Timer card**: `RingTimer` (220 dp) with the time; side label ("Right
   side", "Right hand on top", "Legs straight"); "side 1 of 2 · hold 30 s ·
   tight spot: work up to 60 s"; **−15 s** · **+15 s** · *Skip ›*; caption
   "Mild tension, never pain · beep + buzz to switch sides".
5. "Next: Cross-body shoulder".
6. **Primary**: START (first stretch) → PAUSE / RESUME while timing → DONE ›
   for rep-based items.

**Phases**

| Phase | Ring | Big text | Ends with |
|---|---|---|---|
| Ready | full, grey | hold time | Start |
| Hold | primary, emptying | m:ss | beep + buzz |
| Switch sides | grey, 5 s | seconds | beep → next side |
| Next | grey, 3 s | seconds, "Get into position" | beep → hold |
| Reps | no ring | "8–10 slow rounds" | DONE › |

**Actions**

| Control | Result |
|---|---|
| ±15 s | Changes this stretch's hold (15–60 s), **remembered**; snackbar says so |
| Skip | Next stretch; a skipped stretch doesn't count as done |
| Pause / Resume | Freezes the remaining time |
| ✕ | Stops; snackbar "Morning stretch stopped · 4 of 12 done" |

**Rules**: moves on by itself after the last side (no touch needed);
stored end times (G10); sound and vibration switches apply (G17); screen
stays on during the routine (G9).

---

## ST-2 Stretch done + reach test

<img src="img/stretch-done.png" width="240" alt="Morning stretch done: 12 min, +24 Mobility XP; weekly reach test with two cm steppers">

**Layout**: summary card ("Morning stretch done · 12 min · 12 of 12
stretches · +24 Mobility XP"); **Weekly reach test** card (morning routine,
once a week): text "the gap between your hands behind your back. Filled in
from last week — adjust if it changed."; two rows **Right hand on top** /
**Left hand on top** with cm `Stepper`s (0 = "Touching") and "last week 9
cm"; *Skip the test this week*; **SAVE**.

**Rules**: values pre-filled from last week (one tap if unchanged); saved
to Progress → Body chart (lower = better); Mobility XP +2/min (game on);
not a quest item (ADR-028).

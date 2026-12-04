# 03 Session

> **What this is**: the guided session from the first set to the review.
> **Read it when** you build `SessionPage.qml`, the rest/hold timers, or
> the end-of-session flow. Back to the [UI spec index](README.md).

---

## SS-1 Session: sets

<img src="img/session-set.png" width="240" alt="Session: Box squat, picture and muscle diagram, set table with weight and reps steppers, Log set button">

| | |
|---|---|
| **Job** | Log each set with as few taps as possible, phone on a bench |
| **Opens from** | Plan → START SESSION; mini session bar |
| **Backlog · UC** | F9, F3 · UC-01, UC-12 |
| **Prototype** | ✅ |

**Layout, top to bottom**

1. **Top bar**: ˅ minimise · elapsed "0:01" · "0 of 11 sets" · **Finish**.
2. "1 of 4" (exercise index); **Box squat** (headline) + **Why?**; *why:*
   line; "Last time: 20 lb × 8, 8, 8".
3. **Media card**: clip/picture left, muscle diagram right, "Tap for
   how-to"; legend under it (● Main: Quads, Glutes · ● Helps: Hamstrings, Abs).
4. **Set table**: SET · TARGET · DONE. The current set is open with two
   `Stepper`s (**20 lb**, **8 reps**, `number` 22 sp bold) and a *RIR · type ·
   note ⌄* expander. Done sets show ✓.
5. **Rest bar** after a set ([SS-2](#ss-2-session-rest-timer)).
6. **LOG SET 1: 20 lb × 8** (primary, pre-filled).
7. *‹ Prev exercise* · *Next exercise ›* links.

**Actions**

| Control | Result |
|---|---|
| LOG SET | Saves the set, starts rest, light tick haptic; PR → inline badge only (G11) |
| ± | Weight by the equipment step (5 lb dumbbells), reps by 1 |
| Tap a done set | Edit sheet (weight, reps, RIR, delete + Undo) |
| Media card | How-to sheet |
| ˅ | Minimise → Today with mini bar |
| Finish | Finish sheet ([SS-4](#ss-4-finish-sheet)) |

**Rules**: repeat set = 1 tap (G1); no keyboard (G2); screen stays on (G9);
nothing pops up mid-set (G11); fully offline (G15).

**Wide windows**: from 840 dp, picture and muscle diagram on the left, set table and LOG SET on the right; Enter logs the set, numbers can be typed ([DW-4](11-desktop-and-wide-windows.md#dw-4-pages-and-task-flows)).

---

## SS-2 Session: rest timer

<img src="img/session-rest.png" width="240" alt="Rest bar: 1:29, progress, minus and plus 15 seconds, Skip">

**Layout**: *REST* + countdown (large, tabular) + progress bar + **−15 s** /
**+15 s** + *Skip*. The next set's steppers are ready above.

**Rules**: time from a stored end time — survives app switch and screen-off
(G10); end = sound + vibration + visual (each switchable, G17); default
rest from Settings.

---

## SS-3 Session: timed hold

<img src="img/session-hold.png" width="240" alt="Plank: ring timer 0:30, hold 1 of 3, Start hold 1">

**Layout**: same header and media card; `RingTimer` (timer 56 sp) "0:30 of
0:30"; "hold 1 of 3"; **START HOLD 1**.

**Actions**: Start → 3-2-1 countdown (beeps) → ring runs → end beep +
buzz → logged; ±5 s on the target before starting.

---

## SS-4 Finish sheet

<img src="img/sheet-finish.png" width="220" alt="Finish session? 1 of 11 sets logged. Finish / Keep going">

**Layout**: "Finish session?"; "1 of 11 sets logged."; **FINISH**; *Keep
going*. Finishing early is fine: no warning words (copy rules).

---

## SS-5 Session review ("How was it?")

<img src="img/review.png" width="240" alt="How was it: overall, energy, joints chips, note field, Save">

| | |
|---|---|
| **Job** | 3 taps of feedback that steer the next plan |
| **Backlog · UC** | F10 · UC-28 |

**Layout**: summary line (1 min · 1 sets · 0 PRs · +10 XP); **Overall**:
Rough / OK / Good / Great; **Energy**: Low / Normal / High; **Joints**: Fine /
Stiff / ⚠ Pain; *Note (optional)* field with "Type, or tap the 🎤 on your
keyboard"; **SAVE**.

**Rules**

- Overall and Energy are **pre-picked** from the session, with the reason
  under them ("suggested: only 1 of 11 sets — that's OK").
- **Pain is never pre-picked** ("Pain is never pre-picked — tap it yourself
  if something hurt"). Joints: Pain → [SS-6](#ss-6-pain-check) after Save.

---

## SS-6 Pain check

<img src="img/pain-check.png" width="240" alt="Pain check: which exercise, 0 to 10 chips with 4 selected, red flag chips, verdict 'hold'">

| | |
|---|---|
| **Job** | Record pain for one exercise so the plan can step back |
| **Backlog · UC** | F25 · UC-18, UC-31 (ADR-026) |

**Layout**: *Which exercise?* chips (today's exercises + Not sure); *How
bad, during?* `PainScale` 0–10; *Any of these?* red-flag chips; live
**verdict card**; disclaimer; **SAVE** (enabled once an exercise and a
number or flag are picked).

| Verdict | Card says |
|---|---|
| 0–3 | "OK. Keep it; we'll ask again tomorrow morning." |
| 4–5 | "Hold. Same load next time, no increase. We'll ask again tomorrow morning." |
| > 5 | "Too much. It drops a stage for 2 weeks; the easier version comes back." |
| Red flag | Warning card: "**Stop this exercise.** … please see a doctor or physio … out of your plans until you say it's cleared." |

**Rules**: every report goes into the joint's pain log; the next-morning
check follows ([TD-3](01-today.md#td-3-today-notices)); no XP for pain.

---

## SS-7 Reveal

<img src="img/reveal.png" width="220" alt="Reveal: Session saved, check mark, +10 XP, Nice">

**Layout**: "SESSION SAVED", ✓, **+10 XP** (display); level-ups, quest
progress and unlocks when they happen; **NICE**; "or tap anywhere to close".

**Rules**: game on only; ≤ 1.5 s of motion, never auto-closes; Reduce
motion → a static card (design system, Motion).

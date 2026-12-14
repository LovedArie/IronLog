# 02 Train now

> **What this is**: the wizard that asks 3 quick questions and the plan it
> builds. **Read it when** you build `TrainNowWizard.qml`, `PlanPage.qml`
> or change planner output on screen. Back to the [UI spec index](README.md).

The wizard has 3 steps with `StepDots`, a step counter ("Step 2/3") and a
labelled **‹ Back** link at the bottom-left. The last answer is **outlined**
(dashed) so a repeat is one tap.

---

## TN-1 Time

<img src="img/wizard-time.png" width="220" alt="Wizard step 1: six time cards from 15 to 90 minutes, 30 outlined">

| | |
|---|---|
| **Job** | How much time today |
| **Opens from** | Today → TRAIN NOW |
| **Backlog · UC** | F8 · UC-11 |

**Layout**: question "How much time do you have?"; a 3 × 2 grid of
`ChoiceCard`s: 15 · 20 · 30 · 45 · 60 · 90 min; hint "Outlined: last time.
Tap a time to go on."; then *OR* and one more card: **Just one exercise** —
"Under 10 minutes. For a study break, or a day you don't feel like training."

**Actions**: tap a time → step 2. *Just one exercise* → [TN-4](#tn-4-whats-nearby-cramming-just-one-exercise)
(the situation step is skipped; the counter reads "Step 2/2"). *‹ Cancel*
closes the wizard.

**Rules**: *Just one exercise* is outlined instead of a time when it was
last time's answer (ADR-038).

---

## TN-2 Situation

<img src="img/wizard-situation.png" width="220" alt="Wizard step 2: Normal day, Cramming, Sore or tired, Before my sport">

**Layout**: "How is today?"; four `ChoiceCard`s with a subtitle:

| Card | Subtitle | Next |
|---|---|---|
| Normal day | Full plan for your goal | TN-3 place |
| Cramming | Short, compound-only, no PRs | TN-4 nearby |
| Sore / tired | Mobility + easy cardio | TN-5 sore parts |
| Before my sport | *Badminton* warm-up only — no static holds | Plan (sport warm-up), no step 3 |

**Rules**: a 3rd cramming day in a week counts toward the pause offer
([TD-3](01-today.md#td-3-today-notices)). "Before my sport" shows only if a
sport is set (F28).

---

## TN-3 Place

<img src="img/wizard-place.png" width="220" alt="Wizard step 3: Home or Gym cards, options Quiet and Small space">

**Layout**: "Where are you training?"; **Home** and **Gym** cards, each
with its equipment summary ("DB 5–25 lb, bands, treadmill"); *Options*
chips: *Quiet — no jumps*, *Small space*.

**Actions**: tap a place → plan ([TN-6](#tn-6-plan)).

---

## TN-4 What's nearby (cramming, just one exercise)

<img src="img/wizard-nearby.png" width="220" alt="Cramming: nearby equipment chips">

**Layout**: "What's nearby?"; hint "Ticked = last time. Pick any."; chips:
Dumbbells, Mat, Bands, Chair, Treadmill, None; **BUILD MY PLAN ›**
(*Just one exercise*: **PICK MY EXERCISE ›**, and ‹ goes back to the time step).

**Rules**: *None* clears the others (and the reverse).

---

## TN-5 What feels sore

<img src="img/wizard-sore.png" width="220" alt="Sore: body part chips">

**Layout**: "What feels sore?"; chips: Legs, Back, Shoulders, Arms, Core,
All over; **BUILD MY PLAN ›**. The recovery plan avoids the picked areas.

---

## TN-6 Plan

<img src="img/plan.png" width="240" alt="Today's plan: context line, limits row, warm-up, main with 4 exercises, stretch card, Start session">

| | |
|---|---|
| **Job** | Show today's session and why each part is there |
| **Opens from** | Wizard; Same as last time |
| **Backlog · UC** | F7, F8, F23, F25, F28 · UC-11 |
| **Prototype** | ✅ |

**Layout, top to bottom**

1. **Header**: ‹ back, "Today's plan", total minutes.
2. **Context line**: Home · Normal · about +93 XP (XP only with the game on).
3. **Limits row** (if any limitation): "Inside your limits: **Knee (right) ·
   stage 2** ›".
4. **Note cards** (info style): swaps ("Swapped for safety: Reverse lunge →
   Low step-up (for your knee)"), situation notes.
5. **Warm-up card**: minutes + what ("Easy treadmill 3′ + RAMP drills").
6. **Main card**: minutes; one row per exercise:
   `ExerciseThumb` · "1. Box squat" + **NEW** badge if just unlocked ·
   "3 × 8 · 20 lb" · *why:* line · ⚑ cue for a limitation ("Pad your knee") ·
   **Swap** and **Why?** buttons on the right.
7. **Stretch card**: "Static holds after the session — areas not stretched
   yet this week:" + chips of the picked add-ons (P8).
8. Footer: "ⓘ General guidance, not medical advice. Stop on sharp pain."
9. **START SESSION** (primary).

**Variants**

| Variant | Screenshot | Differences |
|---|---|---|
| Swaps for a limitation | <img src="img/plan-swapped.png" width="120" alt="Plan with a swap note"> | Swap note card at the top; the swapped exercise in place |
| Just one exercise | — | Title "One exercise"; context line "Nearby: … · One exercise"; a 2-minute warm-up (one easy round of the same move); one row, 2 sets; no stretch card; note "One exercise, 2 sets, no PR attempts. Tap Swap to pick a different one." |
| Before my sport | <img src="img/plan-sport.png" width="120" alt="Sport warm-up plan"> | Title "Badminton warm-up"; RAMP 4 steps with letter tiles R/A/M/P (no pictures); no warm-up or stretch card; "After play" card with static stretches |

**Actions**

| Control | Result |
|---|---|
| Thumbnail | How-to sheet ([TN-9](#tn-9-how-to-sheet)) |
| Swap | Swap sheet ([TN-7](#tn-7-swap-sheet)) |
| Why? | Why? sheet ([TN-8](#tn-8-why-sheet)) |
| Limits row | Body limitations ([YU-7](07-you.md#yu-7-body-limitations)) |
| START SESSION | Session ([SS-1](03-session.md#ss-1-session-sets)) |

**Rules**

- The safety filter runs first; every removed or swapped exercise is
  **named with its reason** (ADR-026, ADR-031).
- ≤ 20 min plans keep at most 3 main exercises.
- An exercise already logged today is not planned again; a note names it:
  "Already done today, so not planned again: Box squat." If nothing else
  fits, the plan repeats and says so (ADR-038).
- *Just one exercise* picks the movement trained longest ago. Its session
  is not one of the week's strength sessions; its sets count as usual.
- Weights shown in the user's unit; suggested weights exist on the user's
  real equipment (SE-2).

**Wide windows**: from 840 dp, the picked exercise's how-to shows in a pane on the right; wizard steps are one centred 560 dp column ([DW-4](11-desktop-and-wide-windows.md#dw-4-pages-and-task-flows)).

---

## TN-7 Swap sheet

<img src="img/sheet-swap.png" width="220" alt="Swap sheet: Goblet squat, Wall sit">

**Layout**: "Swap Box squat"; subtitle "Same movement, same limits."; one
`ChoiceCard` per allowed alternative (name + one-line reason).

**Rules**: only alternatives that pass the safety filter are listed; tap →
the row changes, snackbar with Undo. In a one-exercise plan the other
movements are listed too, after the same-movement ones; the subtitle reads
"Same movement first, then the others. Same limits."

---

## TN-8 Why? sheet

<img src="img/sheet-why.png" width="220" alt="Why sheet: title, 5 bullet lines, Got it">

**Layout**: title; 3–5 bullets (each ≤ 25 words); the last line names the
source; **GOT IT**. Used everywhere the app makes a choice.

---

## TN-9 How-to sheet

<img src="img/sheet-howto.png" width="220" alt="How-to sheet: clip, start-to-end picture, muscle diagram, cues">

**Layout**: exercise name; **clip** (`ClipView`, max 300 dp wide); *Start →
end* picture with the numbered dots of the form check; *Form check* (ADR-037):
the front-view and mistake pictures when they exist, then the numbered list:
body part, how it should be, "✕ Avoid: …" for the usual mistake (no picture →
plain dots); *What you should feel* (`FeelChecks`): "✓" rows for what a good
rep feels like and where, "✕ **Not:** …" rows for a feeling that means
something is off, each with its fix, then one line on when to stop (sharp or
joint pain, tingling, dizziness, chest pain). The marks ✓ and ✕ carry the
meaning, not the colour. Sources:
[research/exercise-sensations.md](../research/exercise-sensations.md);
*Muscles* diagram + legend (Main / Helps as text); *How to*: 3
cues. Plank and dead bug: "No muscle diagram yet. Names below."

**Rules**: clip muted, loops; Reduce motion → paused with a play button
(ADR-025).

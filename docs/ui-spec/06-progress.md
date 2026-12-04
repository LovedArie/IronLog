# 06 Progress

> **What this is**: the numbers over time: strength, body, photos. **Read
> it when** you build `ProgressPage.qml`, charts, the check-in or the photo
> screens. Back to the [UI spec index](README.md).

The tab has a segmented control on top: **Strength · Body · Photos**.

**Wide windows**: from 840 dp, cards in two columns, charts at most 720 × 280 dp ([DW-3](11-desktop-and-wide-windows.md#dw-3-the-four-tabs-expanded-and-large)).

---

## PR-1 Strength

<img src="img/progress-strength.png" width="240" alt="Progress Strength: recent PRs, estimated 1RM chart with exercise chips, sets this week per muscle with status, stall notice">

| | |
|---|---|
| **Job** | Am I getting stronger, and is my weekly volume right? |
| **Backlog · UC** | F19 (later), F26 · UC-04, UC-05 |
| **Prototype** | ✅ |

**Layout, top to bottom**

1. **Recent PRs**: rows "Bench press · e1RM 272 lb · 23 Nov" ›.
2. **Estimated 1RM (lb)** + Why?: exercise chips (Bench press · DB row · Box
   squat); `LineChart`, one series, the best point marked, date axis.
3. **Sets this week · target 10–20** + Why?: per muscle a row: name ·
   number · bar · `StatusBadge` (✓ on target / ▼ low / ▲ high: icon + word
   + colour, G13); *Show all muscles*.
4. **Stall notice** (if any): "Box squat stalled for 3 sessions. Plan a
   lighter week?" + Why? (F26 trigger).

**Rules**: one series per chart, one axis (design system); status colours
never next to XP bars (colour rule).

---

## PR-2 Body

<img src="img/progress-body.png" width="240" alt="Progress Body: weekly check-in, weight and waist charts, reach chart, goal tests, progress photos row">

| | |
|---|---|
| **Job** | Body changes and goal tests in one place |
| **Backlog · UC** | F18, F24, F26 · UC-19, UC-33 |

**Layout, top to bottom**

1. **Weekly check-in** "due Sunday" + *Log weight + waist* → [PR-3](#pr-3-weekly-check-in-sheet).
2. **Weight · 6 weeks** (−3.0 lb) and **Waist · 6 weeks** (−2.0 cm) line charts.
3. **Behind-the-back reach · 8 weeks** "lower = better": chart (left hand on
   top) + both sides' latest value and change.
4. **Goal tests · every 4 weeks** "next in 5 days" (or "due now"): rows
   (Badminton: time before gassed 25 min · Single-leg balance 30 s · 30 s ✓
   · Reach test weekly); **Do them now** (→ [CP-2](10-coach-plus.md#cp-2-goal-tests))
   · *How they work*.
5. **Progress photos** "last: 1 week ago" ›.

---

## PR-3 Weekly check-in sheet

<img src="img/sheet-checkin.png" width="220" alt="Weekly check-in: weight and waist steppers, Save, Save and take photos">

**Layout**: "Weekly check-in"; **Weight** stepper (±0.5, user unit);
**Waist** stepper (±0.5 cm); **SAVE**; *Save + take photos*. Values start at
last week's. Later (F25): a 0–10 rating per body limitation.

---

## PR-4 Photos

| Locked | Unlocked |
|---|---|
| <img src="img/photos-locked.png" width="200" alt="Photos locked: Your photos are private, Unlock with fingerprint"> | <img src="img/photos-unlocked.png" width="200" alt="Check-in photos: week 1, 4, 8; Take photos; Compare"> |

| | |
|---|---|
| **Job** | Private progress photos, compared over time |
| **Backlog · UC** | F21 · UC-24, UC-26 (ADR-020) |

**Layout**: locked → 🔒 "Your photos are private" + explanation + **Unlock
with fingerprint**; unlocked → *Check-in photos · Front · Side · Back* grid
by week; **📷 Take photos** · **⇆ Compare**; caption "Photos stay out of
exports and screenshots are blocked on Android."

**Rules**: re-locks when the app goes to the background; never in exports
or the repo; screenshots blocked (`FLAG_SECURE`). Privacy stack from
[feature research 2](../research/feature-research-2.md), recommendation 7.

---

## PR-5 Recovery code

<img src="img/photos-recovery-code.png" width="220" alt="Before your first photo: recovery code, copy, I saved it switch, Continue">

**Layout**: "Before your first photo"; explanation (password locks the
photos; the recovery code is the only other way in); the code (monospace,
grouped) + *Copy code*; "Save it in your password manager or on paper";
switch **I saved it somewhere safe**; **CONTINUE TO CAMERA** (disabled until
the switch is on).

**Rules**: shown once; a new code can be made in Settings (the old one
stops working).

---

## PR-6 Capture

<img src="img/photos-capture.png" width="220" alt="Camera with a ghost outline, ghost slider, pose chips Front Side Back, shutter">

**Layout**: ✕ · "Front · 1 of 3" · *5 s timer*; camera view with the
**ghost** of last time's photo; *Ghost* opacity slider (35 %); pose chips
Front / Side / Back; shutter (72 dp); caption "Encrypted on this phone
before it syncs".

---

## PR-7 Compare

<img src="img/photos-compare.png" width="220" alt="Compare: week 1 vs week 8 with a slider, Slider or Side by side, pose chips, weight and waist table">

**Layout**: ‹ · "Compare" · 🔒; week pickers (Week 1 ⌄, Week 8 ⌄); photo
with a vertical **slider** (or side by side); mode toggle *Slider · Side by
side*; pose chips; table Weight / Waist for both weeks.

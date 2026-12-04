# UI specification

> **What this is**: how every screen of IronLog looks and behaves, as the
> contract for building the QML app. **Read it when** you build or change a
> screen, or check whether a behaviour is a bug.

**Sources of truth, in order:**

1. **This spec.** Screens, layout, actions, states, rules.
2. **[Design system v1](../research/ui-research.md#design-system-v1)** (UI research):
   type scale, spacing, colour roles, motion, haptics. Tokens live there, not
   here.
3. **[Gym usability rules](../research/ui-research.md#gym-usability-rules)**
   G1–G17 (the same doc). Screens below cite them as *G3*, *G10*…
4. **The [UI prototype](../../prototypes/ui-prototype/)** shows the behaviour.
   When it disagrees with this spec, the spec wins and the prototype gets fixed.

Screenshots: the prototype at 390 × 844 (phone), light theme, sample data.

Pages 01–10 describe the **phone** layout. What changes in a wider window,
and with a mouse and keyboard, is page [11](11-desktop-and-wide-windows.md).

---

## Pages

| Page | Screens | Prototype |
|---|---|---|
| [01 Today](01-today.md) | Today (game on / off), notices, mini session bar | ✅ |
| [02 Train now](02-train-now.md) | Wizard (time, situation, place, nearby, sore), plan, Swap, Why?, how-to | ✅ |
| [03 Session](03-session.md) | Guided session (sets, rest, holds), finish, session review, pain check, reveal | ✅ |
| [04 Daily stretch](04-stretch.md) | Stretch player, reach test | ✅ |
| [05 Log](05-log.md) | Day list, entry, add | ✅ |
| [06 Progress](06-progress.md) | Strength, Body, check-in, photos (lock, recovery code, capture, compare) | ✅ |
| [07 You](07-you.md) | Character sheet, skill detail, quest and reward, pause, programs, body limitations, flare-up, game off | ✅ |
| [08 Settings](08-settings.md) | Settings, equipment per place | ✅ |
| [09 Onboarding and account](09-onboarding-and-account.md) | First run, sign in / join, account and sync, recovery, backups | ✅ |
| [10 Coach+](10-coach-plus.md) | "Ready for…" offers, goal tests, cardio program and session, prehab block, sport profile | ✅ |
| [11 Desktop and wide windows](11-desktop-and-wide-windows.md) | Window size classes, rail, two panes, dialogs, mouse and keyboard, the desktop window | Specified, not built |

---

## How a screen is written

Each screen has an **ID** (e.g. `TD-1`), a screenshot, then four parts:

| Part | Says |
|---|---|
| **Card** | Job (one line), opens from, backlog items and use cases, prototype status |
| **Layout** | Regions from top to bottom, with the components used |
| **Actions** | Each control and what it does |
| **States** | Empty, loading, game off, offline, error… and what shows |
| **Rules** | Must-haves: gym rules, ADRs, safety |

---

## 1. App shell

| Part | Rule |
|---|---|
| **Tabs** | Today · Log · Progress · You (ADR-023). Bottom bar below 600 dp wide; **left rail** from 600 dp ([DW-2](11-desktop-and-wide-windows.md#dw-2-shell); built today: rail from 840) |
| **Overlays** | Full-screen flows: Train now wizard, plan, session, stretch player, review, pain check, flare-up, body limitations, settings, photos. **‹ Back** (or **✕** to stop) top-left; title next to it |
| **Bottom sheets** | Short tasks over the current screen: Why?, Swap, how-to, finish, edit, add, check-in, pause, reward, skill detail. Grab handle on top; swipe down **or** a Close button (G7) |
| **Primary button** | One per screen, full width, 56 dp, at the bottom (G3, G4, G6) |
| **Mini session bar** | Above the tabs while a session runs in the background: current exercise and set; tap → back to the session |
| **Snackbar** | Above the bottom controls, 4 s, with **Undo** when something was removed (G12) |
| **Wide windows** | Four size classes by window width; one centred column from 600 dp, two panes from 840 dp, content capped at 1200 dp; sheets become centred dialogs; hover, scrollbars and keyboard (ADR-036). All rules: [page 11](11-desktop-and-wide-windows.md). *Specified, not built* |

### Navigation map

```mermaid
flowchart LR
  subgraph Tabs
    T[Today] --- L[Log] --- P[Progress] --- Y[You]
  end
  T -->|Train now| W[Wizard] --> PL[Plan] --> S[Session] --> R[Session review] --> RV[Reveal]
  R -->|Joints: Pain| PC[Pain check]
  T -->|Same as last time| PL
  T -->|Morning stretch| SP[Stretch player] --> RT[Reach test]
  Y -->|tap a body part| SK[[Skill detail]] -->|Report a flare-up| FL[Flare-up]
  Y -->|Programs → Body limitations| BL[Body limitations] --> FL
  Y -->|⚙| SE[Settings] --> EQ[Equipment]
  P -->|Photos| PH[Photos] --> CA[Capture]
  PH --> CO[Compare]
  L -->|tap entry| EN[[Entry]]
  L -->|+ Add| AD[[Add]]
```

*`[[ ]]` = bottom sheet. Every Why? opens a sheet from where it is.*

---

## 2. Shared patterns

| Pattern | Rule | Where |
|---|---|---|
| **One notice** | Today shows at most **one** notice card, by priority: next-morning pain check > pause running > pause offer > "ready for…" offer > fading warning | TD-1 |
| **Why?** | Every number or choice the app makes has a Why? button → sheet: title, 3–5 short lines, the source, **GOT IT** | everywhere |
| **Pre-picked answers** | The app pre-picks answers it can guess from data and shows the reason ("suggested: same as last time"). **Pain is never pre-picked** | session review, reach test |
| **Offers, not orders** | Stage-ups, intervals, new phases: a card with *Add it* / *Not now* + Why?. Nothing changes until the user accepts (ADR-027) | TD-1, CP-1 |
| **Safety first** | Plans show "Inside your limits: …" and name every swap with its reason (ADR-026, ADR-031) | PL screens |
| **Pain scale** | 11 chips **0–10** (0 = nothing, 10 = worst) + red-flag chips (Swelling, Heat or redness, Locking, Giving way, Can't take weight) + a verdict card that updates live | pain check, flare-up, morning check |
| **Steppers** | `[−] value [+]`, 48 dp buttons; tap the value for a keypad (G2) | sets, check-in, reach test, stage |
| **Never colour alone** | Status = icon or word + colour (G13); pain pins show the number | everywhere |
| **Units** | Weights in the user's unit (lb / kg), stored as entered; cm for body | everywhere |
| **Disclaimer** | "General guidance, not medical advice." under plans, pain and limitation screens | PL, SS-6, YU-7, YU-8 |
| **Empty state** | Says why it's empty and gives one action (research component `EmptyState`) | every list |

### Game on / off (ADR-021)

Game **off** hides: XP, levels, body map, skills, streak, rest tokens,
reward, reveal, "about +N XP". It keeps: the plan, quest-free "This week",
calendar heat map, programs, limitations, pain, stretch, progress. Turning
it back on loses nothing.

### Global states

| State | Shows |
|---|---|
| **Offline** | Sync dot grey + "Offline" in Today's header; everything works (G15); sync resumes by itself |
| **Syncing / synced** | Icon + word: ● Synced · ◌ Syncing… · ▲ Can't sync · ○ This device only (today's build says "This phone only"; [DW-8](11-desktop-and-wide-windows.md#dw-8-words-and-settings)) ([AC-3](09-onboarding-and-account.md#ac-3-account-and-sync)) |
| **Session running** | Mini session bar above the tabs; Train now becomes **Back to session** |
| **Paused (exams, sick…)** | Pause notice on Today; nothing fades; Train now still works |
| **Reduce motion** | Fades instead of slides; clips don't autoplay (play button); no count-ups |
| **Large text (200 %)** | Rows wrap, nothing clips; steppers stack the value above the buttons |
| **Dark theme** | Same layout; tokens from the design system's dark column |
| **Wide window** | Rail, centred column or two panes, dialogs ([DW-1](11-desktop-and-wide-windows.md#dw-1-window-size-classes)) |

---

## 3. Components added since the UI research

The research [component list](../research/ui-research.md#component-list) stays the base. New:

| Component | What it is | Used on |
|---|---|---|
| `ExerciseThumb` | 84 × 62 how-to picture; tap → how-to sheet | plan rows |
| `ClipView` | Muted looping clip, poster = how-to picture; Reduce motion → play button | session, how-to |
| `MuscleDiagram` | Front + back, dark blue = main, light blue = helpers, legend as text | session, how-to |
| `PainScale` | 0–10 chips + red-flag chips + live verdict card | SS-6, YU-8, TD-1 |
| `OfferCard` | Title, reason, *Add it* / *Not now*, Why? | TD-1 |
| `StretchPlayer` | RingTimer + side label + ±15 s + Skip + Pause | ST-1 |
| `SkillSheet` | Mini body map, level, stat row, per-muscle bars, week bars, sparklines, pain & joints | YU-2 |
| `PainPin` | Number (or "!") in a circle on a joint of the body map | YU-1 |
| `LimitationCard` | Joint, side, stage stepper, ladder text, Report a flare-up | YU-7 |
| `StatRow` | 3 equal tiles: big number + word | YU-2 |
| `WeekBars` | 4 bars (3 weeks ago → this week), this week darker | YU-2 |
| `Sparkline` | One-line trend, no axes | YU-2, PR-2 |
| `DayDots` | 7 letter circles, filled = done | TD-1 |

---

## 4. Screen inventory

| ID | Screen | Page | Backlog | Prototype |
|---|---|---|---|---|
| TD-1 | Today, game on | 01 | F8, F14, F24 | ✅ |
| TD-2 | Today, game off | 01 | F12 | ✅ |
| TD-3 | Today notices (pain check, pause, offer, fading) | 01 | F13, F25, F26 | ✅ |
| TD-4 | Mini session bar | 01 | F9 | ✅ |
| TN-1…5 | Wizard: time, situation, place, nearby, sore | 02 | F8 | ✅ |
| TN-6 | Plan (+ swaps, + sport warm-up) | 02 | F7, F8, F25, F28 | ✅ |
| TN-7 | Swap sheet | 02 | F7 | ✅ |
| TN-8 | Why? sheet | 02 | F8 | ✅ |
| TN-9 | How-to sheet | 02 | F23 | ✅ |
| SS-1 | Session: sets | 03 | F9 | ✅ |
| SS-2 | Session: rest timer | 03 | F9 | ✅ |
| SS-3 | Session: timed hold | 03 | F9 | ✅ |
| SS-4 | Finish sheet | 03 | F9 | ✅ |
| SS-5 | Session review | 03 | F10 | ✅ |
| SS-6 | Pain check | 03 | F25 | ✅ |
| SS-7 | Reveal | 03 | F14 | ✅ |
| ST-1 | Stretch player | 04 | F24 | ✅ |
| ST-2 | Stretch done + reach test | 04 | F24 | ✅ |
| LG-1 | Log | 05 | F3, F11 | ✅ |
| LG-2 | Entry sheet (edit, delete, undo) | 05 | F3 | ✅ |
| LG-3 | Add sheet + form | 05 | F11 | ✅ |
| PR-1 | Progress: Strength | 06 | F19 (later), F22→F26 | ✅ |
| PR-2 | Progress: Body (+ reach, goal tests) | 06 | F18, F24, F26 | ✅ |
| PR-3 | Weekly check-in sheet | 06 | F18 | ✅ |
| PR-4 | Photos (locked / unlocked) | 06 | F21 | ✅ |
| PR-5 | Recovery code | 06 | F21 | ✅ |
| PR-6 | Capture | 06 | F21 | ✅ |
| PR-7 | Compare | 06 | F21 | ✅ |
| YU-1 | You, game on (body map, quest, skills, programs, unlocks) | 07 | F12, F14 | ✅ |
| YU-2 | Skill detail sheet | 07 | F12, F25 | ✅ |
| YU-3 | You, game off | 07 | F12 | ✅ |
| YU-4 | Pause sheet | 07 | F13 | ✅ |
| YU-5 | Reward sheet | 07 | F14 | ✅ |
| YU-6 | Programs card | 07 | F6, F27, F28 | ✅ |
| YU-7 | Body limitations | 07 | F25 | ✅ |
| YU-8 | Flare-up | 07 | F25 | ✅ |
| SE-1 | Settings | 08 | F5 | ✅ |
| SE-2 | Equipment per place | 08 | F5 | ✅ |
| ON-1…10 | First run | 09 | F5, F25, F28 | ✅ |
| AC-1…5 | Sign in, join, account & sync, forgot password, backups | 09 | F4, F15–F17 | ✅ |
| CP-1…6 | Offer, goal test, cardio program + talk test, cardio session, prehab block, sport profile | 10 | F26–F28 | ✅ |
| DW-0…10 | Wide windows: size classes, shell, tabs, pages and task flows, dialogs, mouse and keyboard, window, words | 11 | F29 | — |

---

## 5. Copy rules

- Short sentences, plain words, numbers with units ("20 lb × 8", "30 s").
- Say what happens and why: "Reverse lunge → Low step-up (for your knee)".
- No shame or guilt words ("cheat", "failed", "lazy"). Missed days are
  just facts.
- Pain is never praised or rewarded.
- Buttons are verbs: **Start**, **Save**, **Add it**, **Not now**.
- Say **device**, not "phone", in copy that also shows on a PC or in a
  browser ([DW-8](11-desktop-and-wide-windows.md#dw-8-words-and-settings)).

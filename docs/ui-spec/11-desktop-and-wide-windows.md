# 11 Desktop and wide windows

> **What this is**: how every screen changes when the window is wider than a
> phone, and what a mouse and a keyboard add. **Read it when** you build or
> change anything that is laid out by window size, or a sheet, or the app
> shell. Back to the [UI spec index](README.md).
>
> **Status: all 5 steps built, not released** ([DW-10](#dw-10-build-order)
> lists what was left out). Decision: [ADR-036](../adr/ADR-036-adaptive-layout-by-window-size.md).
> Evidence: [desktop and adaptive UI research](../research/desktop-adaptive-ui.md).
> Backlog: **F29**.

Pages 01–10 describe the **compact** (phone) layout. They stay true. This
page says what is different in a wider window; where it says nothing, the
phone layout is used, centred, at its maximum width.

---

## DW-0 What is wrong today

Measured on the 0.7.3 Windows build, sample data, dark theme. Steps 1 to 3
have since fixed every row.

| | |
|---|---|
| <img src="img/desktop-before-today.png" width="420" alt="Today tab in a 1440 by 900 window: a narrow rail on the left, one column of cards against the left edge, and the right 40 percent of the window empty"> | <img src="img/desktop-before-settings.png" width="420" alt="Settings in a 1440 by 900 window: the rail is gone, the column sits against the left edge, the right half is empty"> |
| Today, 1440 × 900 | Settings, 1440 × 900 |

| # | Problem | Where |
|---|---|---|
| 1 | The app opens as a **390 × 844 phone-shaped window** on a PC | `Main.qml` |
| 2 | Content is one column, max 720 dp, **pinned to the left**; about 40 % of a 1440 dp window is empty on the right | every tab and flow |
| 3 | Opening a flow (Settings, Plan…) **covers the rail**, and the column jumps 96 dp to the left | every flow |
| 4 | Top-right actions (Undo, minutes, ⚙) sit at the far window edge, **700 dp away** from the content they belong to | Log, Plan, You |
| 5 | **720 dp wide pill buttons** and a full-width snackbar | Today, Log, Plan |
| 6 | Sheets slide up from the bottom edge of a big window | every sheet |
| 7 | No hover feedback, no visible scrollbar, no keyboard focus, numbers can't be typed | everywhere |
| 8 | Copy says **"phone"** ("This phone only", "on this phone") | Today header, Backups, Account |
| 9 | Settings shows rows that do nothing on a PC (Keep screen on, Vibration) | SE-1 |
| 10 | Window size and position are forgotten at every start | `Main.qml` |

---

## DW-1 Window size classes

Layout follows the **window's width**, never the device type: a narrow
window on a PC gets the phone layout, a desktop browser tab gets the wide
one. Widths in dp (Qt's device-independent pixels).

| Class | Width | Typical | Navigation | Content |
|---|---|---|---|---|
| **Compact** | < 600 | Phone; a narrow PC window | Bottom bar | One column, full width, 16 dp margins (pages 01–10 as written) |
| **Medium** | 600–839 | Small window, tablet upright | **Rail** | One column, **centred**, max 640 dp, 24 dp margins |
| **Expanded** | 840–1199 | Half a monitor, laptop | Rail | **Two panes** where DW-3 gives one, else one centred column |
| **Large** | ≥ 1200 | Maximised on a monitor | Rail | Two panes; the content area stops growing at **1200 dp** and is centred in what is left |

- The rail appears at **600 dp** (today: 840).
- Height below **480 dp** (a very short window): the phone layout whatever
  the width (bottom bar, one centred column, no panes), as the Android
  guidance does; a footer button scrolls with the content instead of
  staying pinned.
- The breakpoints 600, 840 and 1200 are the Android / Material window size
  classes; Windows and the common web frameworks sit within 40 dp of them
  ([research](../research/desktop-adaptive-ui.md)). The pane and column
  widths below are this project's own choices.
- Android stays locked to portrait (`AndroidManifest.xml`), so a phone is
  always compact. A tablet or a foldable gets medium or expanded for free.
- Resizing across a boundary keeps the place: same tab, same open flow,
  same selection, same scroll position where possible, nothing typed is lost.

### Widths

| Token | Value | Used for |
|---|---|---|
| `colMax` | 640 | A single column of cards or a form |
| `readMax` | 560 | Running text, questions, wizard steps, dialogs |
| `paneMain` | 480–720 | The main pane of a two-pane layout (takes the spare width) |
| `paneSide` | 360–440 | The side pane |
| `paneGap` | 24 | Between panes; also the outer margin from medium up |
| `contentMax` | 1200 | Both panes + gap; centred beyond that |
| `railW` | 96 | The rail (unchanged) |

A line of body text never runs past `readMax` (about 70 characters at
16 sp), whatever the card width.

---

## DW-2 Shell

```
compact (< 600)            expanded (840–1199)                  large (≥ 1200)
┌──────────────┐  ┌────┬───────────────────────────┐  ┌────┬──────────────────────────────────────┐
│ Today        │  │ ⌂  │ Today                     │  │ ⌂  │      Today                           │
│ ┌──────────┐ │  │    │ ┌─────────────┐ ┌───────┐ │  │    │      ┌───────────────┐ ┌─────────┐   │
│ │ card     │ │  │ ≡  │ │ main pane   │ │ side  │ │  │ ≡  │      │ main pane     │ │ side    │   │
│ └──────────┘ │  │    │ │             │ │ pane  │ │  │    │      │               │ │ pane    │   │
│ ┌──────────┐ │  │ ↗  │ │             │ │       │ │  │ ↗  │      │               │ │         │   │
│ │ card     │ │  │    │ └─────────────┘ └───────┘ │  │    │      └───────────────┘ └─────────┘   │
│ └──────────┘ │  │ ☺  │                           │  │ ☺  │      ←── at most 1200 dp, centred ──→│
│ [ PRIMARY  ] │  │    │                           │  │    │                                      │
├──┬──┬──┬─────┤  │ ▶  │                           │  │ ▶  │                                      │
│⌂ │≡ │↗ │ ☺   │  └────┴───────────────────────────┘  └────┴──────────────────────────────────────┘
└──┴──┴──┴─────┘   rail: 4 tabs on top, mini session bar (▶) at the bottom
```

| Part | Compact | Medium and wider |
|---|---|---|
| **Tabs** | Bottom bar, 4 items | Left rail, 96 dp, icon + label, the same 4 items in the same order. Selected item: tinted pill behind the icon + primary colour (never colour alone, G13) |
| **Page header** | Title left, actions at the window's right edge | Title and actions are the **width of the content**, so actions sit above the column they act on |
| **Pages** | Full-screen, cover the tabs | Open **inside the content area; the rail stays**. See DW-4 |
| **Task flows** | Full-screen | Cover the whole window, rail hidden. See DW-4 |
| **Sheets** | Slide up from the bottom | **Centred dialog**. See DW-5 |
| **Mini session bar** | Above the tab bar | At the bottom of the rail (icon + elapsed time; exercise and set in the tooltip) |
| **Snackbar** | Above the bottom controls, full width | Bottom-left of the content area, 24 dp from its edges, 344–480 dp wide. Still 4 s, still with Undo |
| **Primary button** | Full width, 56 dp, pinned to the bottom (G3) | 56 dp high, **at most 400 dp wide**, at the end of the column or pane it belongs to. One per screen (G6) |

G3 (primary action in the bottom 40 %) is a thumb rule. It binds the compact
layout only.

---

## DW-3 The four tabs, expanded and large

Medium: each tab is its phone layout, centred, max 640 dp.

### Today (TD-1, TD-2)

```
┌────┬─────────────────────────────────────────────────────────────┐
│    │ Today                                    Fri 4 Dec · ● Synced│
│    │ ┌──────────────────────────────┐ ┌─────────────────────────┐ │
│    │ │ READY FOR…  (the one notice) │ │ WEEKLY QUEST   4 of 5   │ │
│    │ └──────────────────────────────┘ │ ▓▓▓▓▓▓▓▓▓▓▓░░░          │ │
│    │ ┌──────────────────────────────┐ │ ✓ ✓ ✓ ✓ ○               │ │
│    │ │ TODAY                S S M T… │ │ Rest tokens ◆◆          │ │
│    │ │ Morning stretch      [Start] │ │ Reward: movie night ✎   │ │
│    │ │ Add-on stretches     [Start] │ └─────────────────────────┘ │
│    │ │ Prehab · knee        [Start] │ ┌─────────────────────────┐ │
│    │ └──────────────────────────────┘ │ 12 WEEKS    (heat map)  │ │
│    │ [ ▶ TRAIN NOW ]  Same as last time│ └─────────────────────────┘ │
└────┴─────────────────────────────────────────────────────────────┘
```

| Pane | Holds | Notes |
|---|---|---|
| **Main** | The one notice (TD-3) · the Today card · **TRAIN NOW** (≤ 400 dp) with *Same as last time* beside it | The job of the screen (start in ≤ 3 clicks, G16) stays top-left, where the eye lands first |
| **Side** | Weekly quest (game on) or *This week* (game off) · `TrainingHeatMap`, the last 12 weeks | The week at a glance. The heat map is new on Today; the component is the one You shows with the game off (YU-3) |

Still at most one notice. The side pane adds no new notice type.

### Log (LG-1, LG-2)

List on the left, the picked entry on the right (list–detail).

| Pane | Holds | Notes |
|---|---|---|
| **Main (list)** | Day strip, as many days as fit (about 3 weeks at 720 dp) · the day's heading · entry rows · **+ ADD TO FRI 4** · Undo / Redo in the header | The selected entry row is highlighted |
| **Side (detail)** | What the entry sheet (LG-2) shows: title, meta, one row per set, edit, delete | Editing happens in place. Nothing picked: "Pick an entry to see its sets." The first entry of the day is picked by itself |

The Add sheet (LG-3) is a dialog (DW-5). ↑ ↓ move through the entries; ← →
change the day.

### Progress (PR-1, PR-2, PR-4)

The segmented control (Strength · Body · Photos) sits above both panes, max
400 dp wide, left-aligned. Cards flow in two columns; a chart is never
wider than 720 dp or taller than 280 dp.

| Segment | Main | Side |
|---|---|---|
| **Strength** | Estimated 1RM chart with its exercise chips · stall notice | Recent PRs · Sets this week (all muscles shown, no *Show all*) |
| **Body** | Weight chart · Waist chart · Reach chart | Weekly check-in · Goal tests · Progress photos row |
| **Photos** | The grid, 4–6 across, tiles 160–200 dp | — (one pane, full content width) |

Hovering a chart point shows its date and value (the phone shows it on tap).

### You (YU-1, YU-3)

| Pane | Holds | Notes |
|---|---|---|
| **Main** | Total level · **body map card** (front + back, Stamina and Mobility bars, caption) | The map is the centre of the screen; it does not grow past 480 dp tall |
| **Side** | Weekly quest · **all** skills (no *Show all 8*) · Programs card · Unlocks | Scrolls by itself when taller than the window |

Tapping a body part or a skill opens the skill detail (YU-2) as a dialog.
Game off (YU-3): main = Programs card + *This week*; side = heat map.

---

## DW-4 Pages and task flows

Everything that the phone opens full-screen is one of two kinds.

| Kind | Screens | Medium and wider |
|---|---|---|
| **Page**: look something up or change a setting; you may leave at any time | Settings, Equipment, Body limitations, Sport profile, Account and sync, Backups, Cardio program, Photos, Compare | Opens in the content area, **rail visible**, one centred column (`colMax`). ‹ Back top-left of the column. Picking a tab in the rail closes it |
| **Task flow**: one job from start to finish | First run, Sign in, Join, Forgot password, Train now wizard, Plan, Session, Stretch player, Reach test, Prehab block, Session review, Pain check, Flare-up, Goal tests, Talk test, Cardio session, Reveal, Capture | Covers the window, **no rail**, ✕ or ‹ top-left. Layout below |

### Task flows

| Flow | Expanded and large |
|---|---|
| **Wizard steps, first run, sign in, join, review, pain check, flare-up, goal tests, reveal** | One centred column, `readMax` (560 dp), starting 48 dp under the top bar (not vertically centred, so steps don't jump). Choice cards may sit 2 or 3 across inside it. Step dots and the buttons belong to the column, not to the window's bottom edge |
| **Plan (TN-6)** | **Main**: context line, limits row, notes, warm-up, exercise rows, stretch card, **START SESSION**. **Side**: the how-to of the picked exercise (what TN-9 shows: clip or picture, muscle diagram, cues). The first exercise is picked by itself. Swap and Why? are dialogs |
| **Session (SS-1…3)** | **Side on the left** (media): clip or picture at up to 440 dp, muscle diagram, legend, *why* line, "Last time". **Main on the right** (doing): exercise name, set table, rest bar, **LOG SET**, Prev / Next. The top bar (minimise · elapsed · sets · Finish) spans both |
| **Stretch player (ST-1), cardio session (CP-4)** | Picture or part list on the left, `RingTimer` and its controls on the right, each centred in its pane |
| **Capture (PR-6)** | On a PC there is no camera view: the flow is *Choose a file* per pose, with a preview |

Medium: every task flow is its phone layout in one centred column (`colMax`).

---

## DW-5 Sheets become dialogs

From medium up, every bottom sheet opens as a **dialog in the middle of the
window**.

| Part | Rule |
|---|---|
| Size | Width min(560, window − 48); height by content, at most 80 % of the window, then the content scrolls |
| Look | 20 dp corners all round, `surface`, scrim behind. **No grab handle.** Title top-left, ✕ top-right |
| Buttons | Bottom-right of the dialog: the primary button on the right, the other to its left; each as wide as its label (min 96 dp). Destructive actions keep their own colour and word |
| Open / close | Fades and rises 16 dp in 250 ms (Reduce motion: fade only). Closes with ✕, **Esc**, or a click on the scrim (not for the few sheets that must be answered) |
| Keyboard | Focus moves into the dialog and stays there; **Enter** = the primary button; focus returns to the control that opened it |

Both platform guides say the same: on a large window a sheet is centred
and capped, it does not rise full-width from the bottom edge. The earlier
rule "sheets become side panels" (README §1, never built) is replaced by
this. Detail that deserves a pane has one in DW-3 and DW-4
(Log entry, Plan how-to); everything else is a dialog.

---

## DW-6 Mouse and keyboard

These follow the **input device**, not the window width: a mouse on a
narrow window still gets hover; a finger on a wide touch screen still gets
48 dp targets.

### Mouse

| Thing | Rule |
|---|---|
| **Hover** | Every control that can be clicked changes on hover: an 8 % ink overlay on buttons, chips, rows and rail items; cards that open something get the same overlay |
| **Pressed** | 12 % overlay, as on touch |
| **Cursor** | Pointing hand over anything clickable; I-beam over text fields; arrow elsewhere |
| **Scrolling** | Wheel and trackpad scroll the pane under the pointer. A scrollbar (8 dp, at the pane's right edge) shows while scrolling or hovering the pane and can be dragged |
| **Tooltips** | Icon-only buttons (⚙, ✕, ‹, ✎, rail session bar) show their name after 500 ms |
| **Target size** | Unchanged: 48 dp, primary 56 dp. One design for touch and mouse (touch laptops, tablets) |
| **Right-click** | Nothing. No action exists only behind a right-click or a hover |

### Keyboard

| Key | Does |
|---|---|
| **Tab / Shift+Tab** | Next / previous control, top to bottom, main pane before side pane. A 2 dp `primary` focus ring shows when moving by keyboard |
| **Enter / Space** | Activate the focused control. In a dialog or a form, **Enter** = the primary button |
| **Esc** | Close the dialog, else leave the page or flow (same as ‹ Back; a session asks first, as today) |
| **Ctrl+1 … Ctrl+4** | Today · Log · Progress · You |
| **Ctrl+Z / Ctrl+Y** | Undo / redo (exists) |
| **↑ ↓** | Move in a list (Log entries, plan exercises). On a focused stepper: +1 / −1 step |
| **← →** | Previous / next day in the Log; previous / next chip in a chip group |
| **Type a number** | On a focused stepper, typing replaces the value; Enter confirms. G2 ("no keyboard") is a gym rule for touch; with a real keyboard, typing is the fast way |
| **Enter in a session** | LOG SET (the primary button) |

Build note: plain QML items are skipped by Tab unless `activeFocusOnTab`
is set, so every custom control (chip, card, row, stepper) needs it.

The usability lines in the Supplementary Specification (Ctrl+Enter adds a
set, Delete removes the selected set) date from the old desktop UI; this
table replaces them.

---

## DW-7 The window

Windows (and any desktop build). Not Android; in the browser the page is
the window.

| Thing | Rule |
|---|---|
| **First start** | 1200 × 800, centred on the screen; smaller if the screen is smaller (at most 90 % of it) |
| **Later starts** | The last size, position and maximised state. If that place is off-screen now (a monitor was unplugged), fall back to the first-start rule |
| **Minimum** | 360 × 560. Below 600 wide it is the phone layout, which is fine for a small window next to a video |
| **Title** | "IronLog" |
| **`--size W×H`** | Still wins (screenshots, tests) and is not remembered |

**Web app**: the app window is shown maximised so the canvas fills the
browser tab (to be checked on the real build); the same size classes apply,
so an iPhone gets compact and a desktop browser gets expanded or large.
Mouse and keyboard rules apply whenever the browser reports a mouse.

---

## DW-8 Words and settings

| Thing | Rule |
|---|---|
| **"phone"** | Shared copy says **device**: "This device only", "One a day, the last 7, on this device." Copy that is truly about a phone (the Android install steps) keeps "phone" |
| **Keep screen on in session** | Shown only where the app can do it (Android, web with wake lock) |
| **Vibration** | Shown only on devices that vibrate |
| **Exercise pictures, sounds, theme, units** | Unchanged |

---

## DW-9 States

| State | Shows |
|---|---|
| **Window resized across a class** | Layout changes at once, no animation; place, selection and typed text are kept |
| **Two panes, side pane empty** | A one-line hint in the side pane ("Pick an entry to see its sets."), never a blank area |
| **Large text (200 %)** | Size classes are counted in text-scaled units: at 200 % a 1000 dp window lays out as 500 dp, so it falls back to one column by itself |
| **Reduce motion** | Dialogs fade only; no pane slide |
| **Dark theme** | Same layout |
| **Session running** | Rail shows the mini session bar; TRAIN NOW → **Back to session** |

---

## DW-10 Build order

Each step ships by itself and is checked with screenshots at **390 × 844,
700 × 800, 1000 × 700 and 1440 × 900**, light and dark.

| Step | What | Fixes (DW-0) | Size |
|---|---|---|---|
| 1 ✅ built | Window (DW-7) · size classes · rail from 600 · centred column · header as wide as the content · button and snackbar widths · words (DW-8) · the close button closes the window | 1, 2, 4, 5, 8, 9, 10 | S |
| 2 ✅ built | Sheets as dialogs (DW-5) · pages keep the rail (DW-4). The *Keyboard* row of DW-5 (focus in the dialog, Enter = the primary button) comes with step 3; Esc works | 3, 6 | S |
| 3 ✅ built | Mouse and keyboard (DW-6): hover and pressed states, pointing hand, scrollbars, tooltips on icon buttons, focus ring, Tab / Shift+Tab, Enter, Esc, Ctrl+1–4, ← → for the day in Log, typed numbers on a stepper | 7 | M |
| 4 ✅ built | Two panes on the four tabs (DW-3) (`TabPage.panes` + `SidePane`) | uses the spare width | M |
| 5 ✅ built | Two panes in Plan, Session, players (DW-4) (`AppScreen.panes` + `SidePane`) | | M |

After step 2 the app no longer looks wrong on a PC. Steps 4 and 5 are what
make it look made for one.

**Step 5, decided 2026-12-04** (owner): people do train next to the PC, so
the session, the stretch player and the cardio session show two panes, so
that the picture and the timer are both in view without scrolling. The
research note (Hevy, TrainingPeaks and Garmin keep live logging on the
phone) stays true for those apps; it is not this app's choice.

As built: the side pane is on the left and runs down to the window's edge;
the footer (rest bar, primary button, Prev / Next) belongs to the main
pane. In the cardio session the left pane holds the part list and the
clock, the right one speed and incline. In Today's plan the left pane holds
the how-to of the picked exercise (the first one by itself); a click on a
row or its picture picks it.

**The session is a board, not two panes** (2026-12-04, owner: the two-pane
session "looks horrible" on a big screen — a phone column stretched, and an
empty half when an exercise has no picture). From 900 dp wide, up to 1560 dp
of content:

| Column | Holds |
|---|---|
| **Left, 280 dp** (from 1240 dp) | Every exercise of the session: number or ✓, name, dose, sets done. The current one is highlighted; a click jumps to it (`SessionVM.goTo`) |
| **Middle** | *2 of 5*, the name (display size), **Why?** · the picture and the muscle diagram side by side (only the ones that exist) · **How to**: the cues in 18 dp text, muscles in words, why it is in the plan · **Last time** |
| **Right, 380–440 dp** | The timer as a ring (rest for a rep exercise, the hold ring for a hold) · the set table with its steppers · the primary button right under it, as wide as the column · Prev / Next |

In a window under 760 dp tall the rest ring is small, with its buttons
beside it. The items are the phone's own, moved (`Portal`), so a resize
keeps every value.

The stretch player and the cardio session are the same board. Stretch: the
routine's stretches (read-only) · area, name, picture, how-to · the ring,
*Next*, the button. Cardio: the parts of the walk · the clock (128 dp
digits) and the coach line · speed, incline, PAUSE, Finish. Their done
screens stay one column.

**As built, different from the text above** (2026-12-04):

- **Two panes need room for both**, not just 840 dp of window: main ≥ 480 +
  gap 24 + side ≥ 320 = 824 dp of content. With the rail and the margins
  that is a window of about **985 dp** on the tabs and pages, **890 dp** on a
  task flow. Between 840 dp and that, the screen is one centred column.
  (`Theme.panesMin`.)
- Today: *Same as last time* is under TRAIN NOW, not beside it.
- Log: the day strip is the phone's (it scrolls); it does not show more days.
- Progress: charts keep their phone height; no hover read-out on a chart
  point; the Photos grid is the phone's grid in one column.
- Keyboard: the body map parts, the skill rows on You and the photo slots are
  mouse-only. Log day cells are reached with ← →, not Tab.

**Not yet checked by eye** (they need a real mouse): hover states, tooltips,
scrollbars. Light theme was checked on Today and Today's plan only.

## Rules

- **One design, one codebase.** No desktop-only screen, no desktop-only
  feature, no second set of QML files. A wide layout only rearranges what
  the phone layout already has (the Today heat map is the one addition).
- **Nothing is reachable only on wide windows**, and nothing only by hover,
  right-click or a shortcut.
- **Never stretch.** A column, a button, a chart or a line of text has a
  maximum; spare width becomes a second pane or margin.
- Gym rules G1–G17 keep binding the compact layout unchanged.

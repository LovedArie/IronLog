# ADR-036: One UI that adapts by window size; desktop is a first-class target

- **Status:** Proposed
- **Date:** 2026-12-04
- **Deciders:** owner
- **Supersedes:** — *(extends ADR-011 and ADR-023; replaces the "Wide screens" line of the UI spec §1)*

## Context

ADR-011 made IronLog phone-first and listed Windows as a target, but the
UI was only designed and tested at 390 × 844. On a PC the owner finds the
screen "kinda weird". Measured on 0.7.3 (UI spec
[DW-0](../ui-spec/11-desktop-and-wide-windows.md#dw-0-what-is-wrong-today)):

- the app opens as a phone-shaped window;
- in a 1440 dp window the content is one 720 dp column pinned to the left,
  about 40 % of the window is empty;
- flows cover the rail, sheets rise from the bottom edge, buttons are
  720 dp wide;
- no hover, scrollbar, keyboard focus or typed numbers; the window forgets
  its size; copy says "phone".

The same QML also runs as the web app, which people open in desktop
browsers, and would run on an Android tablet. The UI spec promised "rail +
two panes, sheets become side panels" at ≥ 840 dp, without detail; only
the rail was built.

The research ([desktop-adaptive-ui.md](../research/desktop-adaptive-ui.md))
finds that Android, Apple and Microsoft agree on the approach: lay out by
**window size**, never by device type; swap the bottom bar for a rail from
600 dp; cap content width (lines of at most 80 characters); and use spare
width for a second pane instead of stretching. A stretched phone layout is
a named failure in Android's large-screen checklist. Limits of the
evidence: the Material site could not be opened (numbers come from
developer.android.com), and no app was run, only read about.

## Decision

Keep one QML UI and make it adapt to the **window width** in four size
classes (compact < 600, medium 600–839, expanded 840–1199, large ≥ 1200 dp):
bottom bar → rail from 600; one centred column with a maximum width;
two panes from 840 on the screens that gain from them; content capped at
1200. Sheets become centred dialogs from 600. Mouse and keyboard support
follows the input device, not the width. The desktop window opens at
1200 × 800 and remembers its geometry. The full rules are UI spec page
[11](../ui-spec/11-desktop-and-wide-windows.md).

## Consequences

- The Windows app, the web app in a desktop browser and a tablet all get a
  layout made for their size from the same files; a narrow PC window still
  gets the exact phone layout.
- The phone layout (pages 01–10, gym rules G1–G17) does not change, so
  nothing already tested on the phone moves.
- Every screen now has up to three layouts to check. Screenshots are taken
  at four sizes (390 × 844, 700 × 800, 1000 × 700, 1440 × 900) instead of one.
- The shell changes shape: "pages" open inside the content area with the
  rail visible, "task flows" still cover the window. `Main.qml` needs a
  second stack, and `Sheet`, `TabPage` and `AppScreen` each gain a wide form.
- Layouts are built with width bindings, states and `Loader`s. Qt's
  `LayoutItemProxy` would fit, but Qt still marks it a technology preview.
- Two-pane tabs need a selection (which Log entry, which plan exercise)
  that the phone layout never had.
- Risk: the wide layouts drift from the phone ones over time. Held by the
  rule that a wide layout only rearranges what the phone layout has.
- Target sizes stay at 48 dp on desktop, so the app looks roomier than a
  native Windows program. Accepted for one design across touch and mouse.

## Alternatives considered

- **Leave it: a phone-shaped window on the PC** (fixed 390 × 844, not
  resizable). No work, and honest about being a phone app. But the web app
  in a desktop browser cannot be fixed to a size, charts and the Log gain
  from width, and a tablet would get the same stretched column.
- **Centre the phone column only** (steps 1–2 of the build order and stop).
  Cheap, removes most of the "weird". Kept as the first shippable step, not
  the end state: it leaves 60 % of a monitor unused where two panes help
  (Log, Progress, Plan, Session).
- **A separate desktop UI** (own QML files, menus, dense tables). The old
  Qt Widgets UI was exactly this and is being retired (H1); two UIs for one
  owner is twice the work on every feature.
- **Side panels for all sheets** (the earlier spec line). A panel suits
  detail next to a list, not a two-button question; most sheets are short
  questions. Panes are kept where there is a list (Log, Plan), dialogs
  elsewhere.
- **Denser controls on desktop** (32–40 dp rows). Would need a second set
  of sizes through every component; parked until someone asks.
- **Navigation drawer with text labels on large windows.** Four items do
  not need it; the rail already shows labels.

## Sources

- [Desktop and adaptive UI research](../research/desktop-adaptive-ui.md) (2026-12-04)
- UI spec [11 Desktop and wide windows](../ui-spec/11-desktop-and-wide-windows.md)
- ADR-011 (phone-first), ADR-012 (QML UI), ADR-023 (four tabs)

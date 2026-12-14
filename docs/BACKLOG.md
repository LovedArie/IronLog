# Backlog — IronLog

*The one queue. Read it at the start of every working session; it answers
"what next?". How each screen should look: [ui-spec/](ui-spec/README.md). Everything else in `docs/` is a **record**. This file is the
opposite: an item exists in order to be **deleted**.*

---

## How this file works

Same rules as TickTimer's backlog (TickTimer = the owner's earlier Qt timer app, also on the VPS), because they worked:

- **One item per bullet.** When an item is picked up, its reasoning goes in
  `arc42.md` §8 (concept) or a new record in [`adr/`](adr/README.md) — never here.
- **Delete the line when it ships.** No "done" section; `git log -p
  docs/BACKLOG.md` is the archive.
- **Order is the ranking**, highest first. Rank by **risk**, then
  **coverage**, then **criticality** (Larman, Ch. 8 §8.3).
- **Ids are permanent and never reused.** `F7` is always the planner.
- **Cap: ~30 open items.** More than that is a wish list. Parked ideas go
  to *Later* (not counted) and come back if they still matter.
- **Size**: S ≈ one evening · M ≈ a weekend · L ≈ a week or more.
- 👤 = needs the owner (accounts, keys, the VPS, a phone in hand).

---

## Status on branch `qml-app` (2026-12-03)

The QML app was built in one pass from this backlog and the UI spec. The
lines below are **not deleted yet**: delete each one after you have tried it
on your own PC (and a phone, where it matters).

| State | Items |
|---|---|
| Built, with tests and headless screenshots | F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12, F13, F14, F18, F24, F25, F26, F27, F28, H1 |
| Built, with tests and headless screenshots (v0.7, 2026-12-03) | **F15** `ironlog-server` (own small HTTP server, ADR-033; no photo or envelope endpoints) · **F16** sync client, status in the UI; the log is not encrypted (ADR-034) · **F17** join with an invite, separate log per user |
| Built in part | **F21** photos: import from a file, gallery, compare; no camera, no encryption, no recovery code, no sync · **F23** pictures and diagrams shown; clips only with Qt Multimedia · **I4** Android APK built and run on an emulator; web app built and run in desktop Chrome; **neither on a real phone yet** · **I5** deploy files written and rehearsed in an Ubuntu container; not on the real box |
| Not started | I6, I7 (the Release workflow still builds only the Windows zip), AC-4 recovery code, a change-password screen |

Known gaps inside the built items: accepted offers for a lighter week,
jogging, the upper/lower split and the prehab stage-up are stored but not
yet read by the planner; a running walk or talk test does not survive an app
restart; the game-off wording of the fading notice (TD-2) is missing; file
and folder dialogs and the kg paths were not exercised by a screenshot.

---

## Roadmap

| Milestone | Theme | Items | Why in this order |
|---|---|---|---|
| **v0.2** | Foundation | I4 F1 F2 F3 F4 | CI/CD is done (I1–I3). Settle the data format once, and answer the riskiest unknown (QML on Android + web) before building on it |
| **v0.3** | Coach | I7 F5 F25 F6 F7 F11 F8 F9 F10 F23 F24 | The heart of the app: *Train now*. New domain logic → highest design risk |
| **v0.4** | Game & body | F12 F13 F14 F18 F21 | Motivation loop + measuring the main goal (lean); depends on activity logging (F11) |
| **v0.5** | Online | I5 F15 F16 F17 I6 | Proven tech from TickTimer → lower risk, so later |
| **v0.6** | Coach+ | F26 F27 F28 H1 | Adapts over time: gates, goal tests, cardio progression and prehab need weeks of history first. Then retire the old desktop UI |

---

## Now — v0.2 Foundation

*In the order they will be done. Delete this section when v0.2 ships.*

| # | Id | Item |
|---|---|---|
| 1 | I4 | QML spike on the phone |
| 2 | F1 | Schema v2 + migration |
| 3 | F2 | Catalog v2 |
| 4 | F3 | Edit a set + undo |
| 5 | F4 | Backups + CSV export |

---

## Infrastructure

- **I4** Spike in `prototypes/`: one QML screen + one C++ view model, built
  as an Android APK and a WASM page, run on the owner's phone, using a
  `Theme.qml` token singleton (design system v1, ui-research.md). Decides ADR-012. Also proves **camera capture** works on the phone (for F21). *(M)* 👤
- **I5** 👤 VPS: `ironlog.<domain>` DNS record, Caddy block, `ironlog.service`,
  backup timer, `ufw` allowing 22/80/443 only. *(S)*
- **I7** Release workflow also builds the Android APK and the web app
  bundle (RELEASING "Coming later"). Needs I4. *(M)*
- **I6** CD deploy: copy server + web files over SSH, restart, then fail the
  job unless `GET /version` answers the new version. *(M)* 👤 (deploy key)

## Features — data and logging

- **F1** Schema v2 + migration v1→v2. One migration, not five. *(L)*
  - Every record: id, `updatedAt`, tombstone (deleted marker).
  - Sets: weight + unit as entered (kg/lb), RIR, set type, note; **timed
    sets** (plank, wall sit, balance holds) and distance.
  - New record kinds: cardio, mobility, body check-in, pause period,
    rest-token use, user reward, progress photo, **session review**,
    **game-mode change** (ADR-010, arc42 §8.1).
- **F2** Catalog v2: exercise ids and metadata (equipment, primary +
  secondary muscles, movement pattern, **stress per joint** (7 joints) + kneeling /
  impact / deep-bend / overhead flags (ADR-026), stage, rep range);
  seed with the owner's home-kit exercises and stretch routines. *(M)*
- **F3** Edit a set (kg, reps, RIR, type, note) + undo/redo via `QUndoStack`. *(M)*
- **F4** Rotating daily backups (keep 7) + CSV export of all records. *(S)*
  - Screens and CSV format: [UI spec AC-5](ui-spec/09-onboarding-and-account.md#ac-5-backups-and-csv-export) (a zip, one CSV per record type).
- **F11** Log cardio (treadmill time/speed/incline), badminton, and stretch
  routines, alongside strength sets. *(M)*

## Features — coach

- **F5** Profile + onboarding: goal program, units, equipment per place
  (home / gym / limited), weekly availability, "Play it like a game?"
  checkbox. *(M)*
  - Body limitations → starting stages (F25); PAR-Q+ link.
  - "How long since you trained regularly?" → return ramp (P9).
  - Sport and its usual days (F28).
  - Screens: [UI spec ON-1…10](ui-spec/09-onboarding-and-account.md) (prototyped).
- **F25** **Body limitations** (ADR-026; plan-to-features F25). *(L)*
  - Joint + side + stage, for 7 joints. Ladders per joint as data files.
  - Safety filter: every exercise's joint stress ≤ what each stage allows.
  - Swaps and cues by limitation (kneeling → pad or standing version).
  - Pain monitoring 0–10 during + next morning (asked on the next open);
    > 5 or worse next day → down a stage for 2 weeks. Replaces P7's yes/no.
  - Red flags → stop and see a professional; out of plans until "cleared by
    a professional". Weekly 0–10 rating per limitation.
  - **Flare-ups** any time (joint, side, 0–10, red flags) → same rules on the
    joint's stage. Pain log per joint; pins on the body map (≥ 3/10, 7 days).
- **F6** Goal programs as data files: Badminton singles, Lean & toned (upper
  focus), Lean & toned (lower focus), General — each with weekly sessions and
  per-muscle weekly set targets. *(M)*
- **F7** Planner v1: `planner::buildSession()` with rules P1–P11 and a reason
  per item. *(L)*
  - Property test: "never exceeds any limitation's stage".
  - P9 return ramp, P10 one change at a time, P11 past the heaviest weight.
  - Exercise choice: safety filters first, then a score on the Decision
    Report's criteria (arc42 §8.5, ADR-031).
  - *Built 2026-12-13, not released; delete this line after trying it.*
    **No repeats in a day** ([ADR-038](adr/ADR-038-one-exercise-and-no-repeats-in-a-day.md)): an exercise with a set logged today
    is not planned again; the plan names what was left out.
- **F8** *Train now* flow (QML). *(M)*
  - Steps: time → situation (Normal / Cramming / Sore / Before my sport) →
    gym/home or nearby equipment → plan with XP preview.
  - *Sore* asks which body parts. "Same as last time" skips the steps.
  - A **Why?** sheet on every number.
  - After 3 cramming days in a week, Today offers "Start a pause?".
  - *Built 2026-12-13, not released; delete this line after trying it.*
    **Just one exercise** ([ADR-038](adr/ADR-038-one-exercise-and-no-repeats-in-a-day.md), [UI spec TN-1](ui-spec/02-train-now.md#tn-1-time)):
    a card on the time step → what's nearby → one exercise, 2 sets. Saved as
    kind `single`: not one of the week's strength sessions. Still to check by
    hand: the nearby step, the Swap sheet with the other movements, and a
    screenshot for the UI spec.
- **F9** Guided session: step through the plan, log each set inline (one tap
  "repeat last set", +/− steppers), hold timer for timed sets, rest timer. *(M)*
- **F10** **Session review** ("How was it?") at the end of a session. *(M)*
  - Tap chips for overall, energy and joints, **pre-picked from the
    session's data** (one tap to confirm), plus a note (voice through the
    phone keyboard's mic).
  - "Joints: pain" starts the pain check (P7). Answers feed the next plan.
  - Progression gates (P6) are shown as **unlocks**.
- **F23** Exercise pictures in the app (ADR-025). Needs F2. *(M)*
- **F30** **Form check** (ADR-037): per exercise how the back, stance, feet and knees should be, what to tighten, what to avoid. *(M)*
  1. *Built 2026-12-13, not released.* The points for all 29 exercises, numbered dots on the 21 how-to pictures (man and woman), the list in the how-to sheet and on the wide session board.
  2. **Owner, with ChatGPT:** the missing pictures in [assets/exercises/FORM-PICTURES.md](../assets/exercises/FORM-PICTURES.md): first the three that show bad form redone (DB row: rounded upper back · goblet squat: rounded lower back at the bottom · slow step-down: knee falls inward), then the 8 exercises without any picture, then front-view and mistake pictures. The app shows each file as soon as it exists. *2026-12-13: in for the man — DB row and goblet squat redone, the 8 new how-to pictures with dots and clips. The slow step-down followed the same day, as a side view instead of the front view. Still open: all woman versions, the rest of the form and mistake pictures.*
  3. *Written 2026-12-13.* The form reference with sources, one row per exercise: [research/exercise-form.md](research/exercise-form.md). All 29 exercises audited (its §7, §8): the five overstated wordings are changed in `exercises.json`. **To do:** check every new picture against its row in §6.
  4. *Built 2026-12-13, not released.* **What you should feel**: per exercise what a good rep feels like and which feelings mean something is off, each with its fix (`feel`, `notFeel` in `exercises.json`; how-to sheet and wide session board). Every line has a source in [research/exercise-sensations.md](research/exercise-sensations.md). A test requires both lists for every exercise.
  5. **Picture findings to fix** (exercise-form.md §7): six pictures with a small fault at their next redo (wall sit: hands on knees · leg press: legs locked straight · push-up, plank: head lifted · dead bug: head off the mat · hip flexor stretch: no tailbone tuck). **Dots on the woman pictures** miss her body on box squat, DB row, band row, walk and the whole step-down: give each point a second position, or redo those pictures to the man's outline.
  - **Done:** 21 how-to pictures (17 exercises + 4 prehab moves), 15 muscle
    diagrams and 21 clips; 23 of 24 stretches have a picture; **every
    how-to picture also in a woman version** with the same pose (ADR-032).
    All in `assets/exercises/`, listed in `exercises.json`. The UI prototype
    shows them (plan thumbnail, session card, how-to sheet, stretch player,
    Settings → Look → Exercise pictures).
  - **To do:** bundle them as Qt resources; thumbnail on plan rows, card in
    the session, how-to sheet with 3 form cues; diagrams for plank, dead bug
    (refused by ChatGPT's filter) and the 4 prehab moves; a sleeper-stretch
    picture.
- **F24** **Daily stretch** (arc42 §8.17, ADR-028). Needs F2 (stretches in the catalog), F11 (logging). *(M)*
  - **Morning routine**, every day: 12 stretches, ~12 min. Guided player:
    one stretch per screen, hold timer per side, "switch sides" beep + buzz,
    moves on by itself; pause and skip.
  - Holds start at 30 s. Tight spots are marked; ±15 s per stretch is
    remembered, up to 60 s.
  - **Add-ons** (12 more) after a session or in the evening. The planner
    picks areas not stretched yet this week (body coverage).
  - **Reach test** once a week after the towel stretch: hand gap per side →
    chart in Progress → Body.
  - Kept during an exams pause. Static holds never go right before badminton (P8).

## Features — coach+ (adapts over time)

- **F26** **Gates, goal tests and triggers** (ADR-027). Replaces F22. *(M)*
  - One engine, rules in data files: gates (criteria + minimum time),
    triggers ("ready for…", stall → deload), goal tests every 4 weeks.
  - Always an offer the user accepts; never automatic. At most one on Today.
  - Screens: [UI spec CP-1, CP-2](ui-spec/10-coach-plus.md#cp-2-goal-tests) (prototyped).
- **F27** **Cardio program**. *(M)*
  - Talk-test baseline; a weekly table built from it; one change at a time
    (ADR-029). "Too easy / About right / Too hard" for the first 2 weeks.
  - Intervals after 4 weeks of base (a gate); jogging as a trigger, only if
    no limitation forbids impact.
  - Screens: [UI spec CP-3, CP-4](ui-spec/10-coach-plus.md#cp-3-cardio-program-and-talk-test) (prototyped).
- **F28** **Sport profile and prehab blocks** (ADR-030). *(M)*
  - Sport as data: body areas it loads, RAMP warm-up, weak spots.
  - No hard legs within 24 h before a sport day; sport warm-up before play.
  - 10–12 min prehab blocks from limitations + sport, with stages and a
    weekly target. Not part of the quest.
  - Screens: [UI spec CP-5, CP-6](ui-spec/10-coach-plus.md#cp-5-prehab-block) (prototyped).

## Features — game

- **F12** Character sheet: 8 skills, XP from sets/cardio/mobility, level
  curve, total level — all derived from the log (`game::computeSheet`); shown
  as a **body map** where muscles light up by level (assets ready:
  `assets/game/`, shown in the UI prototype). **Game mode is a
  checkbox** (onboarding + settings): off hides XP, levels, streaks and tokens
  and pauses decay; turning it back on loses nothing (ADR-021). *(M)*
  - **Skill detail**: tap a body part, skill row or bar → level, this week's
    sets per muscle vs target, sets per week, strength trend, endurance,
    stretching for the area, limits, pain & joints, recent sessions (arc42 §8.6.1).
- **F13** Game rules v2 (arc42 §8.6). *(M)*
  - Decay starts after 14 days: −0.5 %/day, 3-day warning, never below 50 % of peak.
  - Comeback bonus ×2.
  - **Pause** with a reason (exams / sick / injured / travel), each with a cap.
  - "Sets to next level"; rules carry a version number.
- **F14** Weekly quest and streak. *(M)*
  - Quest done → **rest token** (bank max 2, protects the streak) + **your
    own reward** text. Quest card lists the week's planned sessions.
  - Level-up and quest-complete moments.
  - **Weekly streak**: rest days count, pauses keep it, back-dated logs
    restore a week. Training heat map.
  - *You* tab, game off: program, this week, calendar, "New exercises", Pause.

## Features — online

- **F15** `ironlog-server` (QHttpServer on 127.0.0.1). Live test against a real process. *(L)*
  - Register with an invite code.
  - `/prelogin` + login with a **derived login key** (the server never sees
    the password); device tokens.
  - `GET/PUT /log` with revisions; 409 = conflict, merge and retry.
  - Photo and envelope endpoints; `/version`.
  - Screens: [UI spec AC-1, AC-2, AC-4](ui-spec/09-onboarding-and-account.md#account-screens-shared-rules); password rules in arc42 §8.8.
- **F16** Sync client: dirty flag on `logChanged()`, push/pull, `sync::merge`
  by record id on 409; status shown in the UI; decide whether the log blob
  is encrypted too (arc42 §8.14); that answer also settles "forgot password
  with no recovery code" (UI spec AC-4). Screens: [UI spec AC-3](ui-spec/09-onboarding-and-account.md#ac-3-account-and-sync). *(L)*
- **F17** Partner flow: invite (server admin command) → register → onboarding
  → her own plans and levels, fully separate data. *(S)*

## Features — progress

- **F18** Weekly body check-in (weight + waist) with a 4-week trend line —
  the "lean" signal. *(S)*
- **F21** **Progress photos** (Must). *(L)*
  - Front / side / back at the weekly check-in.
  - Side-by-side compare (week 1 vs now) with a pose-alignment overlay.
  - Stored on the device; synced with **envelope encryption** (ADR-020,
    arc42 §8.14). A **recovery code** is shown at the first photo (and in
    settings). Previews are encrypted too.
  - Never in exports or the repo.

## Features — desktop and wide windows

- **F29** **Wide windows** (ADR-036, [UI spec 11](ui-spec/11-desktop-and-wide-windows.md)). The app looks wrong on a PC: a phone-shaped window, one column pinned to the left. *(L, in five steps that each ship)*
  1. *Built 2026-12-04, not released; delete this line after trying it on the PC.* Window opens at 1200 × 800 and remembers its place · size classes · rail from 600 dp · centred column · button and snackbar widths · "device" instead of "phone". *(S)*
  2. *Built 2026-12-04, not released; delete this line after trying it on the PC.* Sheets as centred dialogs · pages (Settings…) keep the rail. Enter = the primary button and focus inside a dialog come with step 3. *(S)*
  3. *Built 2026-12-04, not released; delete this line after trying it on the PC.* Mouse and keyboard: hover, scrollbars, focus ring, Enter / Esc, Ctrl+1–4, typed numbers. Hover, tooltips and scrollbars still need a look with a real mouse. *(M)*
  4. *Built 2026-12-04, not released; delete this line after trying it on the PC.* Two panes on Today, Log, Progress, You. *(M)*
  5. *Built 2026-12-04, not released; delete this line after trying it on the PC.* Two panes in Plan, Session and the players. *(M)* The session, the stretch player and the cardio session were then rebuilt as three-column boards (list · what to do · timer and button).
  - Left out, listed in UI spec 11 DW-10: more days in the Log strip, wider Photos grid, chart hover read-out, keyboard on the body map, skill rows and photo slots.
  - Check each step with screenshots at 390 × 844, 700 × 800, 1000 × 700 and 1440 × 900.

## Housekeeping

- **H1** Retire the Qt Widgets UI once the QML UI covers everything it does. *(S)*

---

## Later (parked — not counted in the cap)

- AI coach: an LLM that explains or tunes plans **inside** the planner's rules
- **Voice set logging** (AI track): say "eighty for eight" or "same again" →
  a logged set. Speech-to-text with whisper.cpp (on the VPS or on the phone) +
  a rule-based parser in `core/`
- Party view: see your partner's levels (opt-in)
- **F19** More PR types (heaviest weight, best set volume, most reps at a
  weight) + rep-max table per exercise *(parked 2026-11-23 for F25–F28)*
- **F20** Plate and warm-up calculator using the user's real equipment
  *(parked 2026-11-23)*
- Achievements beyond unlocks (streaks, milestones)
- Import from Strong / Hevy CSV
- Supersets / exercise grouping
- Weekly / monthly report (PDF)
- Template editor (build your own program in the app)
- Reminders / notifications
- Automated off-box backups (VPS → elsewhere)
- Windows installer (Inno Setup) — the zip is enough while the phone is the
  main client ([DEVELOPING §5](DEVELOPING.md#5-windows-installer-inno-setup))

## Skipped (decided 2026-11-23, after feature research)

*Not parked — deliberately not doing. Reopen only with new evidence.*

| Skipped | Why |
|---|---|
| Programmable progression rules | Planner rules cover it |
| wger exercise library import | Each entry has its own licence |
| Choice of 1RM formula | One labelled estimate is enough |
| openweight export | Not needed |
| Social feed | Not needed |
| AI-generated workouts | Rule-based planner instead (ADR-013) |
| Nutrition logging | Not needed |

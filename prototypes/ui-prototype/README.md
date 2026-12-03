# UI prototype — 4-tab phone layout

> The written contract for every screen is the [UI specification](../../docs/ui-spec/README.md). When this prototype and the spec disagree, the spec wins and the prototype gets fixed.

**Question it answers:** does the 4-tab layout ([ADR-023](../../docs/adr/ADR-023-four-tab-navigation.md))
house every feature without clutter, on a real phone, before any QML is written?

**Status:** throwaway. Delete it once the QML UI (backlog I4, then v0.2+)
has answered the same question.

## Run it

| Where | How |
|---|---|
| PC | Double-click `index.html` (opens in your browser) |
| Phone, same Wi-Fi | On the PC, in the **repo root**: `python -m http.server 8000` → on the phone: `http://<PC's IP>:8000/prototypes/ui-prototype/` (find the IP with `ipconfig`). The root is needed because the pictures live in `assets/exercises/` |
| Phone, anywhere | The published link, if one was shared |

One page, no internet, no install. It loads the exercise pictures and clips
from `assets/exercises/` (two folders up). **Fake data, nothing is saved** —
reload to start over.

## Try this tour

1. **Train now** → 30 min → Normal → Home → plan. Tap a **thumbnail** for the
   how-to sheet (clip, how-to picture, muscle diagram, form cues). **Start session**. Log sets
   with ±, watch the rest timer, do the plank hold. **Finish** → *How was it?* → Joints: **Pain** →
   pick the exercise, a number 0–10, maybe a red flag → Save.
2. **Today**: the next-morning pain check (0–10). A high number drops that exercise a stage;
   the next plan swaps it ("Swapped for safety").
3. **Today → Ready for…**: an offer (intervals) with **Why?**, *Add it* or *Not now*.
4. **You → Programs → Body limitations**: set Knee stage 1, add Shoulder. Then Train now again:
   reverse lunge becomes step-up; at the gym the bench press is left out.
5. **Train now → Before my sport**: the badminton RAMP warm-up, no static holds.
6. **You**: the body map — darker = higher level, the striped back is fading. **Tap a part** for its detail (sets per muscle, strength, endurance, stretching, pain). In *Pain & joints* → **Report a flare-up** → Knee 7/10 → Save: a "7" appears on the map, the knee drops a stage, and Today asks the next morning. Then **⚙ Settings** → turn *Play it like a game* off. Look at Today and You.
7. **Today → Morning stretch → Start**: hold timer per side, a beep to switch sides, then it moves on by itself. Try +15 s on the towel stretch. At the end: the weekly reach test (hand gap in cm). See it, and the **goal tests**, in **Progress → Body**.
8. **Train now → Cramming** (the 3rd this week) → back on Today: the pause offer.
9. **Progress → Photos** → unlock → *Take photos* (recovery-code prompt) → Compare.
10. **Log** → Sun 22 → Strength B → delete a set → **Undo**.
11. Settings → Theme *Dark*, *Reduce motion*, units *kg*.
12. **First run**: Settings → *Replay first run* (or open the page with `#first-run` at the end of
    the link). 10 steps: goal, days, places, a joint that needs care, a sport, when you last trained,
    game on or off. Then **Train now**: the plan follows your answers (after a long break it starts
    lighter).
13. **Account**: Settings → *Account & sync* → *Sync now*. Then *Prototype only* → **Network** →
    *Down* → Sync now (▲ Can't sync) → *Online* (it syncs by itself). *Sign out of this phone* →
    *Sign in* → password `wrong` three times (the login brake) → *Forgot password?* (the code is on
    the screen). Last, *Backups & CSV export* → Restore → **Undo**.
14. **Coach+**: You → Programs → *Cardio* → **Start today's walk** → *⏩ skip 1 min* a few times
    (beep at each part) → ⌄ (the mini bar) → Finish → Save. Back in Cardio → *Redo the talk test*
    → *⏩ skip 2 min* and answer 5 times. Progress → Body → **Do them now** (3 goal tests). Today →
    *Prehab* **Start**. You → Programs → *Sport*.
15. **Pictures**: Settings → Look → *Exercise pictures* → **Woman**, then Train now or the
    morning stretch: every picture and clip switches.

## What's real, what's fake

| Real (same as the planned app) | Fake (stand-ins) |
|---|---|
| Design tokens: colours, type sizes, 48 px targets, light/dark ([ui-research.md](../../docs/research/ui-research.md)) | Planner: a few hard-coded rules instead of `planner::buildSession()` |
| Screen flow, one primary button per screen, bottom-aligned | XP and levels: simplified, not game rules v2 exactly |
| Timers from stored timestamps (survive switching apps) | Camera and photos: drawn outlines, no real camera |
| Snackbar + Undo, Why? sheets, pre-picked answers | Fingerprint unlock, recovery code, sync |
| Exercise pictures and clips: the real files from `assets/exercises/` (ADR-025) | Cues and muscle lists are typed into `MEDIA`, not read from the catalog (F2) |
| Body limitations: safety filter before anything else, swaps named in the plan, pain 0–10 + next-morning check, red flags (ADR-026) | Joint stress per exercise is typed into `STRESS`; only the knee has a full stage ladder |
| Skill detail and flare-ups: tap a body part; pain log per joint, pins on the map, red flags until cleared | Skill numbers come from `SKILL_INFO` sample data, not computed from the log |
| First run: 10 steps, a draft saved only at the end, summary rows to change an answer ([spec ON-1…10](../../docs/ui-spec/09-onboarding-and-account.md)) | PAR-Q+ opens an info sheet; saving keeps the sample history |
| Pictures: man or woman (Settings → Look → *Exercise pictures*), a picture for 23 of 24 stretches, pictures and clips for the 4 prehab moves (ADR-032) | The sleeper stretch has no picture; the prehab moves have no muscle diagram yet |
| Coach+: goal tests (timer, steppers, choice), cardio program table built by one-change-per-step, talk test, cardio session with parts and intervals, prehab block, sport profile ([spec CP-1…6](../../docs/ui-spec/10-coach-plus.md)) | ⏩ skip buttons stand in for real minutes; only the badminton profile and the knee block are written |
| Account screens: password rules (15+ characters, leaked-password check, Show), errors, login brake, sync states, sign out, restore + undo ([spec AC-1…5](../../docs/ui-spec/09-onboarding-and-account.md#account-screens-shared-rules)) | No network: a *Network* switch fakes it; magic words (`wrong`, `bad`) show errors; the leaked list is 6 samples; the CSV is a preview |
| One "ready for…" offer at a time, with its reason (ADR-027) | The offer, goal-test results, cardio week and prehab block are fixed sample data, not computed |

## How it's built (for reading the code)

| Piece | Code | How it works |
|---|---|---|
| State | `S` | One object holds everything |
| Screens | `view…()` | Each turns `S` into HTML; `render()` redraws from `S` |
| Buttons | `data-a`, `data-v`, `A` | One click handler runs `A[action](value)` — *event delegation*: one listener for the whole app |
| Timers | `restEnds` | Store an end time, not a countdown. A 250 ms tick updates only the numbers |
| Exercise pictures | `PIC`, `howImg()`, `clipVideo()`, `muscleImg()` | `PIC` is the folder: `assets/exercises/` when published, `../../assets/exercises/` in the repo |
| Clip | `<video autoplay muted loop playsinline>` | Muted, so phones allow autoplay. Reduce motion → still, with a play button |
| Body limitations | `S.limitations`, `STRESS`, `fitsLimits()`, `painAction()`, `viewLimits()` | `buildPlan()` runs the safety filter first: each exercise's stress per joint ≤ that limitation's stage, else swap to an allowed alternative or leave it out (the note says which) |
| Daily stretch | `STRETCH`, `ROUTINE`, `viewStretch()` | Phases ready → hold → switch → hold → next; a second 250 ms timer moves between them. ±15 s is kept in `holdSec` |
| Skill detail | `skillSheet()`, `SKILL_INFO`, `painSection()` | A bottom sheet; Stamina and Mobility show minutes instead of sets |
| Flare-ups | `viewFlare()`, `S.painLog`, `S.redFlags`, `painPins()` | Same 0–10 rules as the pain check, on the joint's stage; pins are SVG on the body map |
| Body map | `BODY`, `bodyMap()` | Outlines from `assets/game/bodymap-paths.json`; fill = level shade, or stripes when fading; tap → `skillTap` opens the skill detail sheet |
| First run | `S.onb`, `viewOnboard()`, `onb…` actions | Answers live in a draft (`S.onb`); `onbDone` copies them into `S` in one go, so Back never loses anything |
| Account forms | `S.form`, `field()`, `pwField()`, `formOk()`, `formRefresh()` | Typing updates `S.form` **without** a re-render (a re-render would drop focus); `formRefresh()` only flips the button and the hints |
| Cardio program | `cardioSteps()`, `cardioIdx()` | The table is computed from the talk-test pace, one change per step (P10). Rows are looked up by index: each call builds new objects, so `===` between two calls is never true |
| Cardio session | `S.cs`, `csWhere()`, `_csTick()` | One function turns elapsed time into "which part, which interval, time left"; the tick only re-renders when that answer changes |
| Sync status | `syncState()`, `SYNC` | One function decides the state; Today, Settings and AC-3 all read it, so they never disagree |
| Missing diagram | `NO_DIAGRAM` | Plank and dead bug show a box; the muscle names below still say it all |

*The code-drawn pictures (ADR-024, rejected) were removed on 2026-11-23.
They are in git history (commit `5e66649` and earlier).*

That's the same shape the QML app will have: state in C++ view models,
QML screens that only display it, and actions that change the state.

## Tested

Headless Chrome clicked through all the flows above at 390 × 844 (44 screens, plus
the 10 first-run steps with every NEXT, Back, Skip and summary edit, and the
account screens typed into key by key: errors, brake, network states, restore + undo,
and every Coach+ screen: tests, talk test, walks with intervals, prehab, sport),
and a gallery script rendered every exercise at 5 points of its loop (light + dark):
no JavaScript errors, no tap target under 44 px.

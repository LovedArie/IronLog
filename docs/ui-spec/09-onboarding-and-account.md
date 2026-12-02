# 09 Onboarding and account

> **What this is**: first run (**in the prototype**, with screenshots),
> plus sign in, account and sync, password recovery and backups (**not in
> the prototype yet**: text wireframes). **Read it when** you build F5
> (v0.3) or F4, F15–F17 (v0.2, v0.5). Back to the [UI spec index](README.md).

The account screens use the same patterns as first run: `StepDots`,
`ChoiceCard`, one primary button at the bottom, **‹ Back** top left.

---

## First run (ON-1 … ON-10)

| ON-1 Welcome | ON-2 Account | ON-3 Goal | ON-4 Units, days |
|---|---|---|---|
| <img src="img/onb-welcome.png" width="170" alt="Welcome: IronLog, box squat picture, three promises, Get started, I have an account"> | <img src="img/onb-account.png" width="170" alt="Keep your log in sync? Join with an invite, Sign in, Not now ticked"> | <img src="img/onb-goal.png" width="170" alt="Main goal: four cards, Badminton singles ticked"> | <img src="img/onb-days.png" width="170" alt="lb or kg; weekday chips Mon Wed Fri on; 3 a week hint"> |

| ON-5 Places | ON-6 Body | ON-7 Sport | ON-8 Starting point |
|---|---|---|---|
| <img src="img/onb-places.png" width="170" alt="Home, Gym, Both; home kit chips pre-filled"> | <img src="img/onb-body.png" width="170" alt="Yes; Knee; Right; stage cards in feel words, stage 2 ticked; PAR-Q+ card"> | <img src="img/onb-sport.png" width="170" alt="Sport chips, Badminton on; Saturday picked; day-before rule"> | <img src="img/onb-start.png" width="170" alt="Four choices, 1 to 3 months ticked; lighter start card"> |

| ON-9 Game | ON-10 Ready | First plan after a break |
|---|---|---|
| <img src="img/onb-game.png" width="170" alt="Game on and Game off cards with small previews"> | <img src="img/onb-ready.png" width="170" alt="Summary of every answer; Friday is the day before badminton; morning stretch line; Train now"> | <img src="img/plan-return-ramp.png" width="170" alt="Today's plan with a Lighter start note and 2 sets per exercise"> |

| | |
|---|---|
| **Job** | Set up a plan that fits in about 2 minutes; everything can change later in Settings |
| **Opens from** | First launch. Prototype only: Settings → *Replay first run*, or the page link ending in `#first-run` |
| **Backlog · UC** | F5, F25, F28 · UC-14, UC-23, UC-30 |
| **Prototype** | ✅ |

**Layout, every step**

1. **Top bar**: **‹** Back (none on ON-1) · "Set up" (ON-1: "Welcome") ·
   "Step 3/10".
2. `StepDots`: 10 dots stretched across the width; done and current are
   filled.
3. Headline question, one muted line under it, then the answers.
4. **Bottom**: primary **NEXT** (disabled until the step has an answer) ·
   *Skip* on the skippable steps.

**Steps**

| ID | Asks | Controls | Pre-picked | NEXT needs | Skip |
|---|---|---|---|---|---|
| ON-1 | — | Name, one-line promise, box squat picture, 3 promise cards (plans around your day · logs in one tap · knows your joints), disclaimer. **GET STARTED** · *I have an account* (→ AC-1) | — | — | — |
| ON-2 | "Keep your log in sync?" | **Join with an invite** › (→ AC-2) · **Sign in** › (→ AC-1) · **Not now** — keep everything on this phone | Not now | — | ✅ |
| ON-3 | "What's your main goal?" | 4 `ChoiceCard`s, each with one line: Badminton singles · Lean & toned (upper) · Lean & toned (lower) · General | none | a goal | — |
| ON-4 | "Units and training days" | Segmented **lb / kg** · weekday chips · "**3 a week.** Your goal suggests…" | lb · Mon Wed Fri | ≥ 1 day | — |
| ON-5 | "Where do you train?" | **Home · Gym · Both**. Home or Both → "Your home kit": dumbbell chips and other kit, *pre-filled with a common home kit* (dumbbells 5–25 lb, bands, mat). Gym or Both → a card: full gym assumed, edit in Settings → Places | Home | — | — |
| ON-6 | "Any joint that needs care?" | **No · Yes**. Yes → joint chips (7 joints, several allowed); per joint a card: Left · Right · Both, then 4 stage cards in *how it feels* words, then a caption with what plans will use. **PAR-Q+** card: "7 yes/no questions. Any yes? Check with a doctor first. You can still continue." + *Open the PAR-Q+ ›* | No; a new joint starts at Both, stage 1 | No, or ≥ 1 joint | ✅ |
| ON-7 | "A sport to protect?" | Chips: Badminton · Running · Soccer · Basketball · Climbing · None. A sport → "Usual … days" chips + the sport-day rule card | None; **no day guessed** | None, or ≥ 1 day | ✅ |
| ON-8 | "When did you last train regularly?" | This month · 1–3 months ago · 3–12 months ago · Over a year ago, or never. Anything but *This month* shows the **Lighter start** card | none | an answer | — |
| ON-9 | "Play it like a game?" | Two cards with a tiny preview: **Game on** (levels, body map, quests) · **Game off** (plain progress). "You can switch any time in Settings." | none | a choice | — |
| ON-10 | "Your first plan is ready" | Summary: one row per answer, tap a row to change it. Notes: sport-day clash, morning stretch. **▶ TRAIN NOW** · *Look around first* | — | — | — |

**Stage cards (ON-6)**: the user says what feels OK, never a diagnosis.
The words map 1:1 to the joint's ladder in arc42 §8.18. Knee example:

| Stage | Card says | Plans use |
|---|---|---|
| 1 | Squats to a box feel OK; lunges don't | Low knee stress: box squat, glute bridge, wall sit, low step-up |
| 2 | Lunges and goblet squats feel OK; split squats don't | Stage 1 moves, plus reverse lunge, goblet squat, leg press… |
| 3 | Split squats and deep squats feel OK; jumping doesn't | Stage 1–2 moves, plus Bulgarian split squat, deeper squats |
| 4 | Everything feels OK — I just want care | Everything; jumps only after a readiness gate |

Other joints use generic words until their ladder is written (gentle →
most → heavy → everything).

**ON-10 notes**

- **Sport-day clash**: a training day right before a sport day →
  "Fri is the day before badminton: legs stay light then." (ADR-030: no
  hard leg session within 24 h before.)
- **Morning stretch**: "Each morning a 12-minute stretch waits on Today.
  Static holds only — never right before your sport." (ADR-028, P8.)

**Actions**

| Control | Result |
|---|---|
| NEXT | Next step. Answers stay in a **draft**, nothing changes yet |
| ‹ Back | Previous step; the draft keeps every answer |
| Skip | ON-2 → Not now · ON-6 → No · ON-7 → None; then next |
| Summary row (ON-10) | Opens that step; its button says **DONE** and returns to ON-10 |
| Join / Sign in / I have an account | AC-2 / AC-1. Prototype: an info sheet ("arrives with online sync in v0.5") |
| Open the PAR-Q+ | Opens the questionnaire in the browser. Prototype: an info sheet |
| TRAIN NOW | Saves the draft, opens Train now (TN-1) |
| Look around first | Saves the draft, opens Today; snackbar "All set. Change any answer in You → Settings" |

**What saving changes**

| Answer | Goes to | Seen in |
|---|---|---|
| Goal, days | Profile | You → Programs, Settings → Profile |
| Units | Settings | Every weight |
| Places and kit | Equipment per place (SE-2) | Train now → place; the plan's weights |
| Joints | Body limitations (F25) | Every plan's safety filter, YU limitations |
| Sport, days | Sport profile (F28) | Train now → *Before my sport*; no hard legs the day before |
| Not *This month* | Return ramp (P9) | Plan note "Lighter start, week 1: about 60 % of your normal sets, then +10 % a week until full" |
| Game | Game switch | Today, You |

**States**

| State | Shows |
|---|---|
| Missing answer | NEXT disabled; ON-7 also says "Pick at least one day." |
| Large text | Cards grow; the step scrolls; NEXT stays pinned at the bottom |
| Prototype replay | **‹** on ON-1 closes first run. Saving keeps the sample history, so the rest of the prototype still has data |

**Rules**

- ≤ 10 steps, ≤ 2 minutes; no free typing except names and passwords.
- No guessed answers: only safe defaults are pre-picked (Not now, lb, No,
  None, stage 1). Goal, starting point and game wait for the user.
- Every answer is editable later (Settings, SE-1).
- ON-6 is the safety gate: limitations are self-reported, never a
  diagnosis; a "yes" on the PAR-Q+ never blocks the app (ADR-026).
- Before v0.5 (online), ON-2 shows only *Not now*, so the step is skipped.
  The prototype shows the v0.5 version.

```
┌────────────────────────────┐
│ ‹ Set up         Step 6/10 │
│ ▬▬▬▬▬▬▬▬▬▬▬▬▬▬▬▬▬▬▬▬▬▬▬▬▬▬ │   StepDots, 6 of 10
│ Any joint that needs care?  │   headline
│ ┌────────────┐┌───────────┐ │
│ │ No         ││ Yes ✓     │ │   ChoiceCards
│ └────────────┘└───────────┘ │
│ Knee Shoulder Lower back …  │   joint chips
│ ┌ Knee ───────────────────┐ │
│ │ Left · Right · Both     │ │   segmented
│ │ Stage 2 ✓ Lunges feel OK│ │   stage cards, feel words
│ │ Plans use: …            │ │
│ └─────────────────────────┘ │
│ ⓘ PAR-Q+: any yes → doctor  │
│ [          NEXT          ]  │   primary
└────────────────────────────┘
```

---

## AC-1 Sign in

```
┌────────────────────────────┐
│ ‹ Back                      │
│ Sign in                     │
│ Username   [______________] │
│ Password   [______________] │
│ Server ⌄  ironlog.<domain>  │   collapsed, advanced
│ [         SIGN IN        ]  │
│ Forgot password?            │   → AC-4
└────────────────────────────┘
```

| | |
|---|---|
| **Backlog · UC** | F15, F16 · UC-20 |
| **Errors** | "Wrong username or password." (no hint which) · "Can't reach the server — check your connection." · too many tries → "Too many tries. Wait a minute." (the server's login brake, arc42 §8.8) |

**Rules**: the password never leaves the phone; only the derived login key
does (arc42 §8.14). The keyboard's password manager can fill both fields.

---

## AC-2 Join with an invite

| | |
|---|---|
| **Backlog · UC** | F15, F17 · UC-20, UC-22 |

**Layout**: "Join IronLog"; "Ask the server admin for an invite code.";
**Invite code** · **Username** · **Password** + **Confirm**; strength hint;
**JOIN**. After joining: "Signed in. Your log will sync."; existing local
data uploads on the first sync.

---

## AC-3 Account and sync

```
┌────────────────────────────┐
│ ‹ Settings                  │
│ Account & sync              │
│ ● Synced · 2 min ago        │   dot + words
│ [        SYNC NOW        ]  │
│ Devices                     │
│  Pixel 8 (this phone)  now  │
│  Windows PC          3 days │  Sign out ›
│ Sign out of this phone      │   confirm sheet
└────────────────────────────┘
```

| | |
|---|---|
| **Backlog · UC** | F16 · UC-21 |

| Status | Shows |
|---|---|
| Synced | ● green "Synced · 2 min ago" |
| Syncing | ◌ "Syncing…" |
| Offline | ● grey "Offline — saved on this phone, syncs when you're back" |
| Error | ▲ "Can't sync: server unreachable. Your data is safe on this phone." + *Try again* |

**Conflicts**: none to resolve by hand. Records merge by id: the union of
both phones, the newest edit wins for the same record, and deletes win
(arc42 §8.3). After a merge, a snackbar says "Synced · 3 sets from your
other device".

---

## AC-4 Forgot password (recovery code)

| | |
|---|---|
| **Backlog · UC** | F15, F21 · UC-25 |

**Layout**: "Reset your password"; "Enter the recovery code you saved when
you took your first photo."; **Recovery code** field (grouped, paste
allowed); **New password** + confirm; **RESET**. Then: "Password changed.
Photos re-locked with your new password. Save your new recovery code" →
[PR-5](06-progress.md#pr-5-recovery-code).

**Rules**: lost password **and** code → the server's photo copies can't be
opened by anyone; photos still on a signed-in device are fine and can be
re-uploaded under a new key (arc42 §8.14). The screen says this plainly.

---

## AC-5 Backups and CSV export

| | |
|---|---|
| **Backlog · UC** | F4 · UC-10 |

**Layout**: "Backups & CSV export"; **Automatic backups** "last 7 days, on
this phone" list (date · size) with *Restore* → confirm sheet ("Replace
your log with Mon 23's backup? You can undo this."); **EXPORT CSV** → the
system share or save dialog; caption "Training records only — photos are
never exported."

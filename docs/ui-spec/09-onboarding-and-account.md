# 09 Onboarding and account

> **What this is**: first run, sign in, join, account and sync, password
> recovery, backups and CSV export. All are in the prototype, with
> screenshots. **Read it when** you build F5 (v0.3) or F4, F15–F17 (v0.2,
> v0.5). Back to the [UI spec index](README.md).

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
| Join / Sign in / I have an account | AC-2 / AC-1. Joining continues at ON-3 (a new account has no profile); signing in ends first run (the profile comes from the server) |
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
- ON-2 shows on a **real** first run only (the app, branch `online`: Step
  2/11). A replay from Settings skips it: the account lives in *Account &
  sync*. Signed in already (via ON-1's *I have an account*), ON-2 shows the
  status card instead of the three choices.
- After *Sign in* from first run: an account that already has a plan **ends
  set-up**; a new one continues at ON-3. After *Join*: always ON-3.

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

## Account screens: shared rules

These apply to AC-1, AC-2 and AC-4.

| Rule | How | Source |
|---|---|---|
| Password length | **15 characters or more** (the login is password only); at least 64 allowed; spaces and any letters allowed; **no** "must contain a symbol" rules | arc42 §8.8 (NIST SP 800-63B-4) |
| Leaked passwords | A new password is checked against a list of common and leaked passwords, the whole password at once. Refused → "▲ Too common: it's on a list of leaked passwords. Pick another." The password never leaves the phone (arc42 §8.14), so **the app bundles the list and checks on the phone** | arc42 §8.8 (NIST SP 800-63B-4) |
| Show | **Show / Hide** beside the password field | NIST (SHOULD) |
| Password managers and paste | Allowed. Fields carry the autofill hints `username`, `current-password`, `new-password` | NIST (SHALL) |
| No hints, no forced changes | No password hint; no "change every 90 days" | NIST (SHALL NOT) |
| Typing | Hints update while typing ("12 of 15 characters", "✓ Match"); the primary button turns on when the form is complete | design system |
| Errors | One `alert` card at the top: ▲ + words, danger colour. Network trouble always reads "Can't reach the server — check your connection." | never colour alone |

*Prototype only*: no network. Autocomplete is off there so the browser
never offers to save a made-up password; magic words show the errors
(each screen's caption names them).

---

## AC-1 Sign in

| Empty | Wrong password |
|---|---|
| <img src="img/acct-signin.png" width="200" alt="Sign in: username, password with Show, Server row ironlog.example.com, note that the password never leaves the phone, Sign in disabled, Forgot password"> | <img src="img/acct-signin-error.png" width="200" alt="Red-bordered alert: Wrong username or password, password field emptied"> |

| | |
|---|---|
| **Job** | Get into an existing account on this device |
| **Opens from** | ON-1 *I have an account* · ON-2 *Sign in* · AC-3 (signed out) · AC-2 *I already have an account* |
| **Backlog · UC** | F15, F16 · UC-20 |
| **Prototype** | ✅ |
| **App** | ✅ `SignIn.qml` (branch `online`) — [screenshots](#app-screenshots-branch-online) |

**Layout**: Username · Password + **Show** · **Server** row
(`ironlog.example.com`, tap to edit; most people never touch it) · "Your
password never leaves this phone. Only a key made from it does." ·
primary **SIGN IN** · *Forgot password?* (→ AC-4).

| Error | When | Shows |
|---|---|---|
| Wrong details | Username or password wrong | "Wrong username or password." Never says which one. The password field empties |
| Login brake | 3 wrong tries (the server's brake, arc42 §8.8) | "Too many tries. Wait a minute." The button reads **WAIT A MINUTE**, disabled for the seconds the server sends (`retryAfter`, 60) |
| No connection | Offline or server down | "Can't reach the server — check your connection." |
| Another account's device | This device's log belongs to someone else (ADR-034) | "This device holds arie's log. Sign in as arie here." |

**While signing in** the key is made from the password on the phone (a few
seconds, ADR-033): the button reads **SIGNING IN…** and the caption under
the form says "Making your key from the password — a few seconds…". The
screen waits for the first sync before it closes.

**Server row**: the address built into the app (`IRONLOG_DEFAULT_SERVER`,
ROLLOUT Stage 4) as a row; tap it to edit. A build without one shows the
field, with "The address the server admin gave you." No scheme means
`https://`.

**After signing in** (existing account): from first run, set-up **ends**
(the profile comes from the server) and Today opens; from Settings,
AC-3 opens. Snackbar: "Signed in. Your log and settings synced."

---

## AC-2 Join with an invite

| Filled in | Leaked password |
|---|---|
| <img src="img/acct-join.png" width="200" alt="Join IronLog: invite code 7QX2-KD4P, username, password 18 characters with check, confirm Match, card about photos, Join"> | <img src="img/acct-join-common.png" width="200" alt="Password hint in red: Too common, it's on a list of leaked passwords; Join disabled"> |

| | |
|---|---|
| **Job** | Make a new account with an invite from the server admin |
| **Opens from** | ON-2 *Join with an invite* · AC-3 (signed out) · AC-1 swap |
| **Backlog · UC** | F15, F17 · UC-20, UC-22 |
| **Prototype** | ✅ |
| **App** | ✅ `Join.qml` (branch `online`) |

**Layout**: "Ask the server admin for an invite code." · **Invite code**
(capitals, monospace) · **Username** · **Password** + Show + length hint ·
**Confirm password** + "✓ Match" · info card "Your password also locks
your progress photos. Length matters more than symbols." · primary
**JOIN** (on when all four are filled, ≥ 15 characters, not leaked, and
matching) · *I already have an account* (swaps to AC-1, doesn't stack).

| Error | Shows |
|---|---|
| Bad invite | "That invite code doesn't work. Ask the server admin for a new one." |
| Username taken | "That username is taken. Try another." *(not in the prototype)* |
| Username shape | Hint under the field while typing: "▲ 3–32 characters: letters, digits, . _ -" |
| Username repeated as the password | Password hint: "▲ That's your username repeated. Pick another." |
| No connection | "Can't reach the server — check your connection." |

**After joining** (new account): from first run, set-up **continues** at
ON-3 Goal, because a new account has no profile yet; from Settings, AC-3
opens. Snackbar: "Signed in. Your log will sync." What was logged before
uploads on the first sync.

---

## AC-3 Account and sync

| Synced | Offline | Can't sync | Signed out | Sign out? |
|---|---|---|---|---|
| <img src="img/acct-synced.png" width="150" alt="Green dot Synced 2 min ago, devices Pixel 8 and Windows PC, two devices one log card, Sign out of this phone, Sync now"> | <img src="img/acct-offline.png" width="150" alt="Grey dot Offline, saved on this phone; Sync now disabled"> | <img src="img/acct-error.png" width="150" alt="Red triangle Can't sync, server unreachable, data safe; Try again"> | <img src="img/acct-signedout.png" width="150" alt="This phone only card, Join with an invite, Sign in"> | <img src="img/acct-signout-sheet.png" width="150" alt="Sheet: Sign out of this phone? Your log stays on this phone"> |

| | |
|---|---|
| **Job** | See whether the log is safe and shared; manage devices |
| **Opens from** | Settings → Privacy & data → *Account & sync* (its value shows the short status) |
| **Backlog · UC** | F16 · UC-21 |
| **Prototype** | ✅ (Settings → *Prototype only* → **Network** switches online / offline / down) |
| **App** | ✅ `Account.qml`, `SignOutSheet.qml` (branch `online`) |

**Layout**: status card (icon + words, "Signed in as … · server") ·
**Devices** (this phone + "now"; others with "Last synced 3 days ago" and
*Sign out ›*) · "Two devices, one log" card · *Sign out of this phone*
(danger text) · primary at the bottom.

| Status | Icon | Words | Primary |
|---|---|---|---|
| Synced | ● green | "Synced · 2 min ago" | SYNC NOW |
| Syncing | ◌ blue | "Syncing…" | SYNCING… (disabled) |
| Offline | ● grey | "Offline — saved on this phone, syncs when you're back" | TRY AGAIN *(app: enabled — it only learns it's offline from a failed try, and retries by itself every minute)* |
| Can't sync | ▲ red | "Can't sync: server unreachable. Your data is safe on this phone." | TRY AGAIN |
| Signed out | ○ grey | "This phone only" + "what you logged so far uploads on the first sync" | JOIN WITH AN INVITE · *Sign in* |

The same short status appears on **Today**'s date line ("Mon 23 Nov ·
● Synced") and in the Settings row.

**Actions**

| Control | Result |
|---|---|
| Sync now / Try again | Syncs; snackbar "Synced · 3 sets from your other device" or "Synced · nothing new" |
| Back online | Syncs by itself |
| Other device → Sign out | Confirm sheet "Sign out Windows PC? It stops syncing until someone signs in there again. Its own copy of the log stays on it." Revokes that device's token |
| Sign out of this phone | Confirm sheet "Sign out of this phone? Your log stays on this phone. It stops syncing until you sign in again." |

**Rules**

- **No conflict screen.** Records merge by id: both devices' records are
  kept, the newest edit wins for the same record, a delete beats an older
  edit (arc42 §8.3). The card says this in plain words.
- **Signing out keeps the log on the phone** (the app works without an
  account). *Decision made here; arc42 didn't say.*
- **Signed out by another device**: a card says "This device was signed out
  from another device. Your log stays here." (the app, ADR-034).
- **Signed out, log already owned**: the card says "This phone's log belongs
  to arie. Sign in as arie to sync it again." Another account is refused.
- *On this device* (app): Backups & CSV export ›, and where the log is
  stored — the old "This phone only" screen's content, kept.

---

## AC-4 Forgot password (recovery code)

| Filled in | Done |
|---|---|
| <img src="img/acct-forgot.png" width="200" alt="Reset your password: username, recovery code K7QF-2MZD-9XWA-41PL-HC3E, new password 18 characters, confirm; card Lost the code too; Reset password"> | <img src="img/acct-reset-done.png" width="200" alt="Sheet Password changed: signed in, photos re-locked, recovery code still works"> |

| | |
|---|---|
| **Job** | Get back in with the recovery code after forgetting the password |
| **Opens from** | AC-1 *Forgot password?* |
| **Backlog · UC** | F15, F21 · UC-25 |
| **Prototype** | ✅ |
| **App** | Until F21: a sheet (`ForgotSheet.qml`) — "Ask the server admin to reset your account. Then join again with the same username and a new password." Nothing is lost: signed-in devices hold the whole log. Admin steps: ROLLOUT "Someone forgot their password" |

**Layout**: "Enter the recovery code you saved when you took your first
photo." · **Username** (carried over from AC-1) · **Recovery code**
(monospace; typing or pasting is grouped into `XXXX-XXXX-XXXX-XXXX-XXXX`
by itself) · **New password** + Show + hint · **Confirm** · warning card ·
primary **RESET PASSWORD**.

The username is needed because the server finds the account, and its
salt for the code, by name (arc42 §8.14).

**Warning card (always shown)**: "**Lost the code too?** Photos on the
server can't be opened by anyone, not even the server admin. Everything
on a phone that's still signed in is safe; its photos upload again under
a new key."

| Error | Shows |
|---|---|
| Code doesn't match | "That recovery code doesn't match. Check each group of 4." |
| No connection | "Can't reach the server — check your connection." |

**After reset**: signed in; sheet "Password changed. You're signed in.
Your photos are re-locked with your new password. Your recovery code still
works — keep it safe." The code stays the same because only envelope A is
re-locked; envelope B (the code's) doesn't change (arc42 §8.14). To get a
new code: Settings → *Photo lock & key backup*.

**Open, decided with F16**: what happens with no recovery code at all
(never took a photo). It depends on F16's open question, whether the log
itself is encrypted too. Not encrypted → the server admin can reset the
login and nothing is lost. Encrypted → the log comes back from a device
that's still signed in.

---

## App screenshots (branch `online`)

From the **real app**, not the prototype: Qt 6.8 on Linux in CI, 390 × 844,
against a real `ironlog-server` (two devices: one joins, one signs in).
`tools/spec-shots/shoot-account.sh` makes them; it also fails on any QML
warning. Made 2026-12-03.

| AC-1 Sign in | AC-1 Wrong password | AC-2 Join | ON-2 Account |
|---|---|---|---|
| <img src="img/app-acct-signin.png" width="170" alt="Sign in: username, password with Show, server field (no built-in server in this build), Sign in disabled, Forgot password, Join with an invite instead"> | <img src="img/app-acct-signin-error.png" width="170" alt="Alert card: Wrong username or password"> | <img src="img/app-acct-join.png" width="170" alt="Join IronLog: invite code, username, password with 0 of 15 characters hint, confirm, server, info card about length, Join disabled"> | <img src="img/app-onb-account.png" width="170" alt="Set up step 2 of 11: Keep your log in sync? Join with an invite, Sign in, Not now ticked; Next; Not now"> |

| AC-3 Signed out | AC-3 Just joined | AC-3 Second device | Sign out? | Today |
|---|---|---|---|---|
| <img src="img/app-acct-signedout.png" width="150" alt="This phone only; Two devices one log card; On this device: Backups and where the log is; Join with an invite; Sign in"> | <img src="img/app-acct-joined.png" width="150" alt="Green dot Synced just now, signed in as arie; Devices: this device; Two devices one log; Sign out of this phone; Sync now"> | <img src="img/app-acct-synced.png" width="150" alt="Synced just now; Devices: this device now, the other one Last synced just now with Sign out"> | <img src="img/app-acct-signout-sheet.png" width="150" alt="Sheet: Sign out of this phone? Your log stays on this phone. Sign out, Cancel"> | <img src="img/app-today-synced.png" width="150" alt="Today: date line Mon 23 Nov, green dot Synced"> |

---

## AC-5 Backups and CSV export

| Backups | Restore? | CSV |
|---|---|---|
| <img src="img/acct-backups.png" width="170" alt="Automatic backups: Mon 23 today to Tue 17 with sizes and Restore; CSV export text; Export CSV"> | <img src="img/acct-restore-sheet.png" width="170" alt="Sheet: Replace your log with Sun 22's backup? Restore, Cancel"> | <img src="img/acct-csv.png" width="170" alt="Sheet sets.csv: header and three rows, share or save dialog note"> |

| | |
|---|---|
| **Job** | Undo a disaster; take the data elsewhere |
| **Opens from** | Settings → Privacy & data → *Backups & CSV export* |
| **Backlog · UC** | F4 · UC-10 |
| **Prototype** | ✅ |

**Layout**: **Automatic backups** "One a day, the last 7, on this phone.
They work without an account." · 7 rows (day · size · *Restore*) ·
**CSV export**: what's inside, "Photos are never exported." · primary
**EXPORT CSV**.

**Actions**

| Control | Result |
|---|---|
| Restore | Confirm sheet "Replace your log with Sun 22's backup? Changes made after Sun 22 are replaced. You can undo this." → snackbar "Log restored from Sun 22's backup · UNDO" |
| Export CSV | The phone's Share / Save dialog with `ironlog-2026-11-23.zip`: one CSV per record type (sets, cardio, stretching, body check-ins, pain reports) |

**CSV format** (sets file; the others follow the same style):

```
date,time,exercise,set,weight,unit,reps,rir,note
2026-11-22,18:04,Goblet squat,1,25,lb,10,2,
```

ISO dates, the unit each record was logged in, empty cells for optional
fields. *Decision made here: F4 only said "CSV export of all records".*

**Rules**: backups are the 7 daily copies of arc42 §8.2; photos never
leave through export (arc42 §8.14).

---

Sources: [NIST SP 800-63B-4, Authenticators §3.1.1.2](https://pages.nist.gov/800-63-4/sp800-63b/authenticators)
(password length, blocklist, show option, password managers, no hints,
no forced changes).

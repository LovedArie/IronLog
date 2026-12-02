# 09 Onboarding and account

> **What this is**: screens **not in the prototype yet**: first run, sign
> in, account and sync, password recovery, backups. **Read it when** you
> build F5 (v0.3) or F4, F15–F17 (v0.2, v0.5). Back to the
> [UI spec index](README.md).

Wireframes are text until the prototype has these screens. They use the
same patterns: `StepDots`, `ChoiceCard`, one primary button at the bottom,
labelled **‹ Back**.

---

## First run (ON-1 … ON-10)

| | |
|---|---|
| **Job** | Set up a plan that fits in about 2 minutes; everything can change later in Settings |
| **Backlog · UC** | F5, F25, F28 · UC-14, UC-23, UC-30 |
| **Prototype** | ⬜ |

| ID | Step | Asks | Controls | Default | Skip |
|---|---|---|---|---|---|
| ON-1 | Welcome | — | "IronLog plans today's workout around your time, place and body." **Get started** · *I have an account* (→ AC-1) | — | — |
| ON-2 | Account | Join, sign in, or stay on this phone | **Join with an invite** (→ AC-2) · *Sign in* · *Not now — keep it on this phone* | Not now | ✅ |
| ON-3 | Goal | Your main goal | `ChoiceCard`s: Badminton singles · Lean & toned (upper) · Lean & toned (lower) · General, each with one line | — | — |
| ON-4 | Units and days | Unit and training days | Segmented lb / kg · weekday chips · "3 a week" hint from the goal | lb · goal's days | — |
| ON-5 | Places | Where you train and with what | Home / Gym / Both cards → the SE-2 editor, pre-filled with common home kit | Home | — |
| ON-6 | Body | "Any joint that needs care?" | **No** · **Yes** → joint chips, side, stage as plain-language cards from the ladder (e.g. knee 1: "Squats to a box feel OK; lunges don't"). PAR-Q+ card + link: "Any yes? Check with a doctor first. You can still continue." | No | ✅ |
| ON-7 | Sport | A sport to protect | chips: Badminton · Running · Soccer · Basketball · Climbing · None; then its usual days | None | ✅ |
| ON-8 | Starting point | "When did you last train regularly?" | This month · 1–3 months · 3–12 months · Over a year or never → return ramp (P9) | — | — |
| ON-9 | Game | "Play it like a game?" | Two preview cards: **Game on** (levels, body map, quests) · **Game off** (plain progress). "You can switch any time." | — | — |
| ON-10 | Ready | — | Summary (goal, days, places, limits); "Your first plan is ready"; **TRAIN NOW** · *Look around first*. A line introduces the morning stretch | — | — |

```
┌────────────────────────────┐
│ ‹ Back            ●●●●●○○○○○│   StepDots, 6 of 10
│ Any joint that needs care?  │   headline
│ ┌────────────┐┌───────────┐ │
│ │ No         ││ Yes       │ │   ChoiceCards
│ └────────────┘└───────────┘ │
│ (Yes →) Knee Shoulder Lower │   joint chips
│ back  Ankle  Hip  Wrist Neck│
│ Left · Right · Both         │   segmented
│ ┌─────────────────────────┐ │
│ │ Stage 1: squats to a    │ │   stage cards, plain words
│ │ box feel OK, lunges not │ │
│ └─────────────────────────┘ │
│ ⓘ PAR-Q+: any yes → doctor  │
│ [          NEXT          ]  │   primary
└────────────────────────────┘
```

**Rules**

- ≤ 10 steps, ≤ 2 minutes; no free typing except names and passwords.
- Every answer is editable later (Settings, SE-1).
- ON-6 is the safety gate: limitations are self-reported, never a
  diagnosis; a "yes" on the PAR-Q+ never blocks the app (ADR-026).
- Before v0.5 (online), ON-2 shows only *Not now*.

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

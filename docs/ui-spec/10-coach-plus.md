# 10 Coach+ (v0.6)

> **What this is**: screens for F26–F28: offers, goal tests, the cardio
> program and session, prehab blocks, sport profiles. Only the offer card
> is in the prototype. **Read it when** you plan v0.6. Back to the
> [UI spec index](README.md).

---

## CP-1 "Ready for…" offer card

Prototyped on Today: see [TD-3](01-today.md#td-3-today-notices), notice 4.

| | |
|---|---|
| **Backlog · UC** | F26 · UC-32 (ADR-027) |

**Layout**: overline *Ready for…* + **Why?**; title ("Intervals, once a
week"); reason + question ("4 weeks of zone 2 walks done, no pain. Add 6 ×
(1 min faster + 2 min easy) to one walk a week?"); **Add it** · *Not now*.

**Rules**: one at a time on Today; *Not now* → hidden 7 days; accepted →
snackbar "Added — from next week" and the program changes from the next
plan on; never automatic.

---

## CP-2 Goal test

```
┌────────────────────────────┐
│ ✕   Goal test   1 of 3      │
│ Single-leg balance          │   title
│ Stand on one leg, hands on  │   how, 2 lines
│ hips. Stop when you touch   │
│ down.  Last: 30 s each leg  │
│        ◯  0:18              │   RingTimer counting up
│  Right leg                  │
│ [          STOP          ]  │
└────────────────────────────┘
```

| | |
|---|---|
| **Backlog · UC** | F26 · UC-33 |

**Flow**: a Today offer "Goal tests are due (3, ~10 min)" → one test per
screen: what and how (picture where there is one), safety line, then the
input: a **timer** (holds, balance), a **stepper** (reps, cm), or a **choice**
(time before gassed: 10 / 15 / 20 / 25 / 30+ min after the next game) →
result vs last ("+7 min") → next test → summary.

**Rules**: a test can be skipped; results go to Progress → Body; a passed
gate shows as an unlock or an offer, never by itself.

---

## CP-3 Cardio program

```
┌────────────────────────────┐
│ ‹ Back   Cardio program     │
│ Week 3 of 8 · 2 sessions/wk │
│ Wk  Time  Speed     Incline │   example numbers
│ 1–2 25′   2.5–2.8   4–5 %   │
│▶3–4 30′   2.8–3.0   5–6 % ◀ │   this week, highlighted
│ 5–6 35′   3.0–3.2   6–7 %   │
│ 7–8 40′   3.2–3.5   7–8 %   │
│ Next change: speed only     │
│ Intervals: after week 4     │   gate status
│ Redo the talk test ›        │
└────────────────────────────┘
```

| | |
|---|---|
| **Backlog** | F27 (ADR-029) |

**Talk-test baseline** (first time, or *Redo*): 10-minute guided walk.
Every 2 minutes it asks "Can you talk but not sing?" **Yes, harder** / **That's
it** / **Too hard** and suggests a pace. The result becomes week 1.

**Rules**: the table is built from the baseline (the numbers above are an
example); one change per step
(P10); jogging appears only as an offer (F26), and only if no limitation
forbids impact.

---

## CP-4 Cardio session

```
┌────────────────────────────┐
│ ˅  Zone 2 walk   Week 3     │
│ Warm-up · Main · Cool-down  │   segment chips, current filled
│        24:10                │   timer 56 sp
│ Speed  3.0 mph   [−] [+]    │
│ Incline  6 %     [−] [+]    │
│ Talk test: can talk, not sing│
│ [          PAUSE         ]  │
│ Finish                      │
└────────────────────────────┘
```

| | |
|---|---|
| **Backlog · UC** | F27, F11 · UC-13 |

**Flow**: 5 min easy → main → 5 min easy, a beep at each change; interval
sessions cue "Faster now — 1 min" / "Easy — 2 min" with beep + buzz. At the
end (first 2 weeks): **Too easy · About right · Too hard**, which adjusts the
next step. Logged as a `CardioEntry`; Stamina XP.

**Rules**: same timer rules as the session (stored times, G10); "Don't
hold the rails" tip once.

---

## CP-5 Prehab block

Reuses the guided session screens ([SS-1](03-session.md#ss-1-session-sets),
[SS-3](03-session.md#ss-3-session-timed-hold)) with a block header:
"**Knee stability · stage 1** · ~10 min · 2 of 3 this week".

| | |
|---|---|
| **Backlog · UC** | F28 · UC-34 (ADR-030) |

**Rules**: shows on Today's Today card as a row like the stretches, on rest
days or after cardio; counts in the weekly plan, not the quest; a stage-up
comes as an offer after 2 clean weeks.

---

## CP-6 Sport profile

| | |
|---|---|
| **Backlog** | F28 (ADR-030) |

**Layout** (Settings → Sport): sport chips; usual days (weekday chips);
*Warm-up* preview (RAMP: 4 steps with minutes); *Weak spots* list
(badminton: wrists, inner thighs, back of the shoulder, knee control) with
the add-ons and prehab that cover them; caption "No hard leg session within
24 h before a sport day."

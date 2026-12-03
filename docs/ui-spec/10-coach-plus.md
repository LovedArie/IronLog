# 10 Coach+ (v0.6)

> **What this is**: screens for F26–F28: offers, goal tests, the cardio
> program, the talk test, the cardio session, prehab blocks and the sport
> profile. All are in the prototype, with screenshots. **Read it when** you
> plan v0.6. Back to the [UI spec index](README.md).

Rules come from arc42 §8.19–§8.21 and ADR-027, 029, 030. The numbers on
these screens are the sample user's; the app builds them from each
person's own baseline.

---

## CP-1 Offer card on Today

| Ready for… | Goal tests are due |
|---|---|
| see [TD-1](01-today.md#td-1-today-game-on) | <img src="img/cp-offer-goaltests.png" width="200" alt="Today: Goal tests are due card, 3 tests about 10 min, Start and Not now"> |

| | |
|---|---|
| **Job** | Suggest the next step, with its reason, without changing anything by itself |
| **Opens from** | Today, notice 4 in [TD-3](01-today.md#td-3-today-notices) |
| **Backlog · UC** | F26 · UC-32 (ADR-027) |
| **Prototype** | ✅ |

| Kind | Overline · title | Text | Buttons |
|---|---|---|---|
| Trigger | *Ready for…* · "Intervals, once a week" | "4 weeks of zone 2 walks done, no pain. Add 6 × (1 min faster + 2 min easy) to one walk a week?" | **Add it** · *Not now* · Why? |
| Tests due | *Goal tests are due* · "3 tests · about 10 min" | "Balance, reach and time before gassed. They show what's getting better." | **Start** (→ CP-2) · *Not now* · Why? |

**Rules**: one card at a time; *Not now* hides it for 7 days; *Add it* →
snackbar "Intervals added — one walk a week, from next week"; nothing
changes unless the user says yes.

---

## CP-2 Goal tests

| Balance, timing | Balance, result | Reach | Time before gassed | Done |
|---|---|---|---|---|
| <img src="img/cp-gt-balance.png" width="150" alt="Single-leg balance: how, safety line, right leg timer 0:18 counting up, Stop right leg"> | <img src="img/cp-gt-balance-result.png" width="150" alt="Right 34 s +4 up, left 31 s +1 up, last time 30 and 30"> | <img src="img/cp-gt-reach.png" width="150" alt="Reach test: steppers 8 cm and 15 cm, last week 9 and 16"> | <img src="img/cp-gt-gassed.png" width="150" alt="Time before gassed: chips 10 to 30+, 30+ picked, last time 25 min"> | <img src="img/cp-gt-done.png" width="150" alt="Tests done: three results with arrows, phase 2 balance check passed, XP badges, Finish"> |

| | |
|---|---|
| **Job** | Measure the goals every 4 weeks, so progress is a number |
| **Opens from** | CP-1 *Start* · Progress → Body → *Do them now* ([PR-2](06-progress.md#pr-2-body)) |
| **Backlog · UC** | F26 · UC-33 |
| **Prototype** | ✅ |

**Layout**: ✕ · "Goal tests" · "1 of 3"; `StepDots`; test name + Why?;
how (2–3 lines); ⓘ safety line; the input card; primary at the bottom;
*Skip this test* (or *Ask me after Saturday's game*).

| Test | Input | Rules |
|---|---|---|
| Single-leg balance | **Timer counting up**, right leg then left. START → STOP; stops by itself at 60 s | Result vs last for each leg. Both ≥ 30 s → "✓ one of the checks for phase 2 (jump training)" |
| Reach test | **Steppers** in cm, each side, pre-filled from last week | Smaller is better. Replaces this week's weekly reach value (one per week) |
| Time before gassed | **Choice**: 10 · 15 · 20 · 25 · 30+ min | Not pre-picked. *Ask me after Saturday's game* leaves it open |

**Results**: "+4 ↑" = better, "−1 ↓" = worse; for the reach test a smaller
gap is better, so "−1 ↑". Arrow + sign + words, never colour alone. A
caption says one test is one day: sleep and stress move it a little.

**Finish** → saved to Progress → Body; snackbar "Saved to Progress → Body ·
next tests in 4 weeks"; game on: +10 XP to each tested skill.

**Rules**: any test can be skipped; ✕ stops without saving; a passed gate
shows as an unlock or an offer, never by itself.

---

## CP-3 Cardio program and talk test

| Program | Talk test, asking | Talk test, result |
|---|---|---|
| <img src="img/cp-cardio-program.png" width="190" alt="Cardio program: week 5 of 8, table of 4 steps with week 5–6 marked, next change +5 min week 7, intervals offered on Today, jogging not yet, redo talk test, Start today's walk 45 min"> | <img src="img/cp-talk-ask.png" width="190" alt="Talk test 4:00 of 10:00, treadmill 2.7 mph 5 %, question card with three answers"> | <img src="img/cp-talk-result.png" width="190" alt="Your easy pace 2.7 mph at 5 %, the five answers, Save pace"> |

| | |
|---|---|
| **Job** | See this week's walk and how it grows; find the easy pace |
| **Opens from** | You → Programs → *Cardio* ([YU-6](07-you.md#yu-6-programs-card)) |
| **Backlog** | F27 (ADR-029) |
| **Prototype** | ✅ |

**Program layout**: "Week 5 of 8 · 2 walks a week" + "Built from your talk
test (date): 2.8 mph at 5 %. Each walk adds 5 min easy before and after."
· the table · *Next change* · *Intervals* · *Jogging* · *Redo the talk
test* › · primary **▶ START TODAY'S WALK · 45′**.

**The table** has 4 rows of 2 weeks: Weeks · Main · Speed · Incline ·
Change. This week has ▶, bold and a tint. Built by **one change per step**
(P10): +5 min until 40 min, then speed (+0.2 mph) and incline (+1 %) take
turns. From a 2.8 mph / 5 % talk test:

| Weeks | Main | Speed | Incline | Change |
|---|---|---|---|---|
| 1–2 | 25′ | 2.8 mph | 5 % | talk test |
| 3–4 | 30′ | 2.8 mph | 5 % | +5 min |
| ▶ 5–6 | 35′ | 2.8 mph | 5 % | +5 min |
| 7–8 | 40′ | 2.8 mph | 5 % | +5 min |

*Main* is the main block; every walk adds 5 min easy before and after.

| Row | Shows |
|---|---|
| Next change | "+5 min · week 7" |
| Intervals | "after week 4" → "offered on Today" (CP-1) → "✓ once a week" |
| Jogging | "Not offered yet: a joint limitation keeps impact out" (knee, ankle, hip or lower back below stage 4, or a red flag), else "Offered after 2 weeks at 40 min and 8 pain-free weeks" |

**Talk test** (first time, or *Redo*): 10 minutes. The treadmill starts
0.3 mph under the current pace. Every 2 minutes (beep + buzz) it asks
"Can you talk, but not sing?":

| Answer | Subline | Effect |
|---|---|---|
| **Yes, harder** | Easy: I could sing | +0.2 mph |
| **That's it** | Talking works, singing doesn't | keep |
| **Too hard** | I can't finish a sentence | −0.2 mph |

After 5 answers: "Your easy (zone 2) pace: 2.7 mph at 5 % incline", the 5
answers, **SAVE PACE** · *Don't save*. Only the speed changes; the incline
stays. Saving a redo changes the pace from the next walk **and keeps the
current week**. *Decision made here: arc42 only covered the first test.*

---

## CP-4 Cardio session

| Zone 2 walk | Interval walk | Done (weeks 1–2) |
|---|---|---|
| <img src="img/cp-walk-main.png" width="190" alt="Zone 2 walk week 5: Warm-up done, Main current, Cool-down; 28:10 main left; speed and incline steppers; talk test line; rail tip; Pause, Finish"> | <img src="img/cp-walk-interval.png" width="190" alt="Interval walk: red-bordered Faster now 1 min, 1 of 6; speed 3.3 mph"> | <img src="img/cp-walk-done.png" width="190" alt="Walk done: 40 minutes, 2.8 mph, 5 % incline, +80 Stamina XP, How was the pace: Too easy, About right ticked, Too hard; Save walk"> |

| | |
|---|---|
| **Job** | Walk the planned pace without thinking about the clock |
| **Opens from** | CP-3 *Start today's walk* |
| **Backlog · UC** | F27, F11 · UC-13 |
| **Prototype** | ✅ |

**Layout**: ⌄ minimise · title · "Week 5"; part chips *✓ Warm-up · 5′* ·
*● Main · 35′* · *Cool-down · 5′*; big timer (time left in this part) +
total; interval card when there is one; **Speed** and **Incline**
steppers; one coaching line; **PAUSE** / **▶ RESUME** · *Finish*.

| Part | Pace | Coaching line |
|---|---|---|
| Warm-up, 5 min | 0.5 mph slower, 4 % less incline | "Easy pace: let your breathing settle." |
| Main | the week's row | "Talk test: you can talk, but not sing." |
| Interval walk, first 18 min of main | 6 × (**▲ Faster now — 1 min**, +0.5 mph; **Easy — 2 min**) with "1 of 6" and a countdown | "Breathing hard is fine for this minute." |
| Cool-down, 5 min | as warm-up | as warm-up |

**Actions**

| Control | Result |
|---|---|
| − / + | ±0.1 mph or ±1 % for this part; the next part starts from its plan again |
| ⌄ | Mini bar "▶ Zone 2 walk · Main · 33:58 left ⌃" above the tabs ([TD-4](01-today.md#td-4-mini-session-bar)) |
| Pause / Resume | The clock stops; stored times, so locking the phone never loses time (G10) |
| Finish, or the cool-down ends | Done screen: minutes, speed, incline, Stamina XP (+2/min, +3 for intervals) |
| Save walk | `CardioEntry`; ticks a cardio session in the week; Today shows "✓ Zone 2 walk"; snackbar "Saved: Zone 2 walk, 40 min · +80 Stamina XP" |

**Rules**

- A beep + buzz at every part change and every interval change.
- "How was the pace?" (**Too easy** · **About right** · **Too hard**,
  *About right* pre-picked) only in weeks 1–2; it moves the next walk ±0.2 mph.
- "Don't hold the rails — fingertips for balance are fine." shows until
  the first walk is saved.

---

## CP-5 Prehab block

| On Today | In the session |
|---|---|
| <img src="img/cp-today-prehab.png" width="200" alt="Today card: morning stretch, add-on stretches, Prehab knee stability stage 1, about 10 min, 1 of 3 this week, Start"> | <img src="img/cp-prehab-session.png" width="200" alt="Session with block header Knee stability stage 1, about 10 min, block 2 of 3 this week; slow step-down 2 of 4"> |

| | |
|---|---|
| **Job** | Keep a weak joint strong in 10 minutes, a few times a week |
| **Opens from** | Today card 3: *Prehab · knee stability · stage 1* **[Start]** |
| **Backlog · UC** | F28 · UC-34 (ADR-030) |
| **Prototype** | ✅ |

**Layout**: the guided session ([SS-1](03-session.md#ss-1-session-sets),
[SS-3](03-session.md#ss-3-session-timed-hold)) with a block header: "**Knee
stability · stage 1** · ~10 min · block 2 of 3 this week".

**Knee stability, stage 1** (from arc42 §8.21, as data): single-leg
balance 2 × 30 s each leg · slow step-down 2 × 8 · side plank 2 × 20 s
each side · bird dog 2 × 8.

**Rules**

- Chosen from limitations + sport; no limitation that has a block → no row.
- The row shows until 3 blocks are done this week, best on rest days or
  after cardio.
- **Counts in the weekly plan, not the quest**: finishing never ticks a
  quest session, so skipping it never threatens a streak.
- Stage up comes as an offer (CP-1) after 2 clean weeks.

---

## CP-6 Sport profile

<img src="img/cp-sport.png" width="240" alt="Sport: chips with Badminton on, usual days Sat, rule line, RAMP warm-up with 4 lettered rows and minutes, weak spots and what covers them">

| | |
|---|---|
| **Job** | Protect sport days and see what covers the sport's weak spots |
| **Opens from** | You → Programs → *Sport* · Settings → Profile → *Sport* |
| **Backlog** | F28 (ADR-030) |
| **Prototype** | ✅ |

**Layout**: sport chips (Badminton · Running · Soccer · Basketball ·
Climbing · None); **Usual days** weekday chips; "No hard leg session within
24 h before a sport day."; **Before play · moving warm-up** card: R A M P
rows with minutes (3′ · 2′ · 3′ · 3′) + "Train now → *Before my sport*. No
static holds before play."; **Weak spots and what covers them**.

| Weak spot (badminton) | Covered by |
|---|---|
| Wrists and forearms | Add-on stretches: wrist flexor, wrist extensor |
| Inner thighs | Add-on stretches: butterfly, side lunge |
| Back of the shoulder | Add-on stretch: sleeper stretch |
| Spine rotation | Add-on stretch: open book |
| Knee control | Prehab: knee stability (2–3 a week) |

**Rules**: changes apply at once (a settings screen); a sport with no
profile yet says "The running profile isn't written yet. You get the
general warm-up; no weak spots listed."; *None* hides the rest.

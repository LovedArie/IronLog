# 01 Today

> **What this is**: the home tab: what to do now, and one thing to know.
> **Read it when** you build `TodayPage.qml` or change what Today shows.
> Back to the [UI spec index](README.md).

---

## TD-1 Today (game on)

<img src="img/today.png" width="240" alt="Today tab, game on: weekly quest card, a 'ready for' offer card, the Today card with the morning stretch, Train now and Same as last time buttons">

| | |
|---|---|
| **Job** | Start today's training in ≤ 3 taps (G16) and see the week at a glance |
| **Opens from** | App start; the Today tab |
| **Backlog · UC** | F8, F14, F24 · UC-11, UC-29 |
| **Prototype** | ✅ |

**Layout, top to bottom**

1. **Header**: "Today" (headline), date, sync status (dot + word).
2. **Card 1, Weekly quest**: progress bar (`xp`), "2 of 5 done", one chip per
   planned session (✓ done, ○ to do), rest tokens (◆ earned, ◇ empty),
   *Reward: …* link.
3. **Card 2, one notice**: the highest of the five notices in [TD-3](#td-3-today-notices).
   Missing when nothing applies.
4. **Card 3, Today**: `DayDots` for the morning stretch over the last 7
   days; rows *Morning stretch · ~12 min · 12 stretches* **[Start]**, then
   everything done today (✓ name · meta · XP badge), then *Add-on
   stretches* **[Start]**, then *Prehab · knee stability · stage 1 · ~10 min
   · 1 of 3 this week* **[Start]** ([CP-5](10-coach-plus.md#cp-5-prehab-block),
   only with a limitation that has a block, until 3 this week); link *Why
   stretch in the morning?*
5. **Bottom**: **▶ TRAIN NOW** (primary), *Same as last time: 30′ · Normal ·
   Home* (secondary).

**Actions**

| Control | Result |
|---|---|
| TRAIN NOW | Opens the wizard ([TN-1](02-train-now.md#tn-1-time)) |
| Same as last time | Builds the plan with last time's answers → plan ([TN-6](02-train-now.md#tn-6-plan)) |
| Quest chip | Nothing (status only) |
| Reward link | Reward sheet ([YU-5](07-you.md#yu-5-reward-sheet)) |
| Start (stretch row) | Stretch player ([ST-1](04-stretch.md#st-1-stretch-player)) |
| Why stretch…? | Why? sheet |

**States**

| State | Shows |
|---|---|
| Morning stretch done | Its row moves to the done list with ✓ and "+24 Mobility" |
| Nothing done yet | Card 3 holds only the two stretch rows |
| Session running | Mini session bar ([TD-4](#td-4-mini-session-bar)); TRAIN NOW → **Back to session** |
| Offline | Header: grey dot + "Offline" |
| Dark theme | <img src="img/today-dark.png" width="120" alt="Today in dark theme"> |

**Rules**

- At most **3 cards**; never two notices (README §2).
- Primary actions in the bottom 40 % (G3); one primary button (G6).
- Same as last time → first set in ≤ 3 taps (G16).

**Wide windows**: from 840 dp, notice + Today card + buttons on the left, weekly quest and heat map on the right ([DW-3](11-desktop-and-wide-windows.md#dw-3-the-four-tabs-expanded-and-large)).

---

## TD-2 Today (game off)

<img src="img/today-game-off.png" width="240" alt="Today with the game off: This week card without XP">

| | |
|---|---|
| **Job** | The same Today, without game words |
| **Backlog** | F12 (ADR-021) |
| **Prototype** | ✅ |

Same as TD-1, except: Card 1 is **This week · 2 of 5 planned** (primary
colour, no rest tokens, no reward); no XP badges; the fading notice says
"Back not trained for 11 days" instead of "starts fading".

---

## TD-3 Today notices

Only **one** shows, in this order of priority:

| # | Notice | When | Buttons | Screenshot |
|---|---|---|---|---|
| 1 | **How does it feel this morning?** "After reverse lunge yesterday (4/10 during)" or "Your knee flared up yesterday (7/10)" + 0–10 chips | First open the morning after a pain report or flare-up | Tap a number → verdict snackbar; the rule applies (P7) | <img src="img/today-morning-check.png" width="110" alt="Morning pain check"> |
| 2 | **Paused · Exams**: "14 days · nothing fades · quest: 2 strength + 1 cardio" | A pause is running | End pause | <img src="img/today-pause.png" width="110" alt="Pause notice"> |
| 3 | **3 cramming days this week**: offers an exams pause | 3rd cramming day in a week, not dismissed | Start exams pause · Not now | — |
| 4 | **Ready for…** or **Goal tests are due** ([CP-1](10-coach-plus.md#cp-1-offer-card-on-today)) | A trigger fired, or tests are due (ADR-027) | Add it / Start · Not now · Why? | see TD-1 |
| 5 | **Back starts fading in 3 days.** Train now will add a back move | A skill fades within 3 days | Why? | — |

**Rules**

- "Not now" hides an offer for **7 days** (Q14).
- The morning check is asked **once**; ignoring it all day counts as "no
  answer" and nothing changes.
- Notices never block Train now.

---

## TD-4 Mini session bar

<img src="img/today-session-running.png" width="240" alt="Today with the mini session bar above the tabs: Box squat, set 1 of 3">

| | |
|---|---|
| **Job** | Keep a running session one tap away |
| **Opens from** | Session → minimise (˅) |
| **Backlog** | F9 |
| **Prototype** | ✅ |

**Layout**: a primary-coloured bar above the tab bar: ▶ *Box squat · set 1
of 3* and ˄. During rest it shows the rest countdown.

**Actions**: tap anywhere → back to the session ([SS-1](03-session.md#ss-1-session-sets)).

**Rules**: the rest timer keeps running (stored end time, G10); the screen
may sleep while minimised (G9).

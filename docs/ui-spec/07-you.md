# 07 You

> **What this is**: the character sheet (game on) or plain progress (game
> off), programs, body limitations and flare-ups. **Read it when** you
> build `YouPage.qml`, the body map, the skill detail or the limitation
> screens. Back to the [UI spec index](README.md).

---

## YU-1 You (game on)

<img src="img/you-game-on.png" width="240" alt="You: total level, body map with fading back, Stamina and Mobility bars, weekly quest, skills, programs, unlocks">

| | |
|---|---|
| **Job** | See your body level up, part by part |
| **Opens from** | You tab |
| **Backlog · UC** | F12, F14 · UC-15, UC-17 |
| **Prototype** | ✅ |

**Layout, top to bottom**

1. **Header**: "You" · **Pause** · ⚙ settings.
2. "Total level 38" + *How XP works*.
3. **Body map card**: front + back (`BodyMap`), each skill area in the `xp`
   hue (darker = higher), **stripes** = fading, **pain pins** (a number, or
   "!" for a red flag) on joints with recent pain; *FRONT* / *BACK* labels;
   **Stamina** and **Mobility** bars under it; caption "Darker = higher
   level · stripes = fading soon · red number = recent pain (0–10). Tap a
   part for its detail."
4. **Weekly quest**: chips, "2 of 5 · streak 6 wk", rest tokens, *Reward:
   movie night ✎*.
5. **Skills**: top 3 rows (name · L4 · `XpBar` · "12" sets to next level or
   "fading") + *Show all 8 skills*.
6. **Programs card** ([YU-6](#yu-6-programs-card)).
7. **Unlocks (2)**: "Reverse lunge — 3 pain-free weeks · Ring row" ›.

**Actions**

| Control | Result |
|---|---|
| Body area, skill row, Stamina/Mobility bar, pain pin | Skill detail ([YU-2](#yu-2-skill-detail-sheet)) |
| Pause | Pause sheet ([YU-4](#yu-4-pause-sheet)) |
| Reward link | Reward sheet ([YU-5](#yu-5-reward-sheet)) |
| ⚙ | Settings ([SE-1](08-settings.md#se-1-settings)) |

**Rules**: body map = one hue light → dark (colour-blind rule) + stripes
(texture) + text levels; map outlines come from `assets/game/` (F12).

**Wide windows**: from 840 dp, body map on the left; quest, all skills, programs and unlocks on the right ([DW-3](11-desktop-and-wide-windows.md#dw-3-the-four-tabs-expanded-and-large)).

---

## YU-2 Skill detail sheet

| Body part (Legs) | Stamina |
|---|---|
| <img src="img/skill-legs.png" width="220" alt="Legs detail: mini map, level, stat row, muscles vs target, sets per week, strength sparklines, endurance, mobility, limits, pain and joints, recent, Train now"> | <img src="img/skill-stamina.png" width="220" alt="Stamina detail: minutes, sessions, XP, sessions list, minutes per week, cardio program and test"> |

| | |
|---|---|
| **Job** | Everything one body part got: work, strength, endurance, stretching, pain |
| **Opens from** | Tap a body area, skill row, bar or pain pin |
| **Backlog · UC** | F12, F25 · UC-35 (arc42 §8.6.1) |
| **Prototype** | ✅ |

**Layout (body part), top to bottom**

1. Mini body map with only this area in `xp`.
2. **Legs · level 5** · "4 sets to level 6 · comeback ×2" (or **FADING**
   badge + "Fading in 3 days — train it this week"); XP bar + "180 of 250 XP".
3. **This week**: `StatRow` (sets · sessions · XP); per muscle: name · bar ·
   number · tag Below / On / Above; caption "One set can count for several
   muscles; helper work counts ½."; "Last trained: Sun 22 · Strength B
   (yesterday)".
4. **Sets per week**: `WeekBars` (3 weeks ago → this week).
5. **Strength · estimated 1RM, 4 weeks**: rows name · `Sparkline` · value ·
   (change).
6. **Endurance**: best holds / reps.
7. **Mobility for this area**: the stretches that cover it.
8. **Limits**: the user's limitations on this part's joints ›.
9. **Pain & joints**: per joint "Knee (right) · stage 2 · Last: 1/10 ·
   weekly rating · Sun 22" + sparkline of the last levels; **Report a
   flare-up**.
10. **Recent**: last sessions.
11. **TRAIN NOW** (or **TRAIN BACK NOW** when fading) · *Close*.

**Stamina / Mobility**: no map or muscles; header says minutes to the next
level; This week (minutes · sessions or mornings · XP); minutes per week;
Stamina → cardio program week + time-before-gassed test; Mobility → reach
test sparklines.

**Rules**: every number is derived from the log (ADR-014); game off → the
sheet opens from Progress instead, without level and XP.

---

## YU-3 You (game off)

<img src="img/you-game-off.png" width="240" alt="You with game off: programs card, this week, 12-week training calendar">

**Layout**: header "You" · ⚙; **Programs card**; **This week · 2 of 5
planned** (chips); **Training calendar · 12 weeks** (`CalendarHeatmap`,
darker = more). No body map, XP, streak or tokens (ADR-021).

---

## YU-4 Pause sheet

<img src="img/sheet-pause.png" width="220" alt="Pause sheet: reasons Exams Sick Injured Travel, days stepper, Start pause">

**Layout**: "Pause"; "Nothing fades while paused, and your streak is
kept."; reason chips **Exams · Sick · Injured · Travel**; days `Stepper`;
cap line ("Up to 21 days for exams. Weekly target: 2 strength + 1
cardio."); **START PAUSE**.

**Rules**: caps exams 21, sick 14, injured 42, travel 21 days (ADR-022);
the morning stretch stays during exams (ADR-028).

---

## YU-5 Reward sheet

<img src="img/sheet-reward.png" width="220" alt="Your weekly reward: text field, Save">

**Layout**: "Your weekly reward"; "Shown when you complete a weekly quest.
Anything that feels like a treat to you."; text field; **SAVE**. No food
or "cheat" suggestions (ADR-022).

---

## YU-6 Programs card

Part of YU-1 and YU-3 (see their screenshots).

| Row | Shows | Opens |
|---|---|---|
| Goal program | Badminton singles · Strength A/B, 3 a week | Program info |
| Cardio | Week 5 of 8 · 35 min · 2.8 mph · 5 % · next: +5 min | [CP-3](10-coach-plus.md#cp-3-cardio-program-and-talk-test) |
| Sport | Badminton · Sat · no hard legs the day before (or "none · Pick one…") | [CP-6](10-coach-plus.md#cp-6-sport-profile) |
| Prehab | Knee stability · stage 1 · 1 of 3 this week · ~10 min (only with a block) | Why? (F28) |
| Body limitations | Knee (right) · stage 2 | [YU-7](#yu-7-body-limitations) |

---

## YU-7 Body limitations

<img src="img/limits.png" width="240" alt="Body limitations: knee card with side, stage stepper, ladder text, report a flare-up; add a joint chips; PAR-Q+ card">

| | |
|---|---|
| **Job** | Tell the app which joint needs care; every plan stays inside it |
| **Opens from** | Programs card; Settings → Body limitations; plan's limits row; skill detail |
| **Backlog · UC** | F5, F25 · UC-30 (ADR-026) |
| **Prototype** | ✅ |

**Layout, top to bottom**

1. ‹ · "Body limitations".
2. Intro: "Tell IronLog which joint needs care. Every plan stays inside its
   stage — nothing overrides that. Start low: the app offers a step up
   after 2 good weeks."
3. **Red-flag cards** (if any): "Shoulder: red flag" + **Cleared by a
   professional**.
4. **One `LimitationCard` per joint**: name · *Remove*; side segmented
   (Left · Right · Both); **Stage** stepper (1–4); ladder text for the stage
   ("+ medium: reverse lunge, goblet squat…"); "Lowered from stage 2 for 2
   weeks after a flare-up" when so; *Report a flare-up*.
5. **Add a joint**: chips for the joints not added (+ Shoulder, + Lower
   back, + Ankle, + Hip, + Wrist, + Neck). New joints start at stage 1.
6. **Before you start**: PAR-Q+ explanation + *Open the PAR-Q+* link.
7. Disclaimer: "General guidance, not medical advice. IronLog never
   diagnoses…"

**Rules**: Remove → snackbar with Undo; stage-ups are normally **offered**
(F26), but the user can set the stage here.

---

## YU-8 Flare-up

<img src="img/flare.png" width="240" alt="Report a flare-up: joint chips, side, 0 to 10 with 7 selected, red flag chips, verdict: knee drops from stage 2 to 1 for 2 weeks">

| | |
|---|---|
| **Job** | Register pain any time, so the app adjusts |
| **Opens from** | Skill detail → Report a flare-up; limitation card |
| **Backlog · UC** | F25 · UC-31 |
| **Prototype** | ✅ |

**Layout**: ‹ · "Report a flare-up"; **Where?** joint chips (pre-picked
from where it was opened); side segmented; **How bad, right now?**
`PainScale`; **Any of these?** red flags; live verdict card; disclaimer;
**SAVE**.

| Input | Verdict card | After Save |
|---|---|---|
| 0–3 | "noted. Plans stay the same" | Logged; morning check |
| 4–5 | "hold: no increases for your knee this week" | Logged; morning check |
| > 5 | "your knee drops from stage 2 to 1 for 2 weeks" (no limitation yet → "added at stage 1") | Stage lowered; pin on the body map; morning check |
| Red flag | "**Stop exercises that load your knee.** … see a doctor or physio …" | Joint out of plans until *Cleared by a professional* |

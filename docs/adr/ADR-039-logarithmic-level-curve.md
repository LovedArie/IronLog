# ADR-039: A logarithmic level curve — each level costs 20 % more

- **Status:** Accepted
- **Date:** 2026-12-14
- **Deciders:** owner
- **Supersedes:** — (changes one row of ADR-022: the level curve; game rules v3)

## Context

The owner, 2026-12-14: *"XP distribution seems linear. Research shows
beginner lifters gain fast and veterans plateau, so XP gain should be
logarithmic, not linear."*

How it worked (game rules v2, ADR-022):

- **XP is linear**: a set gives 10 XP to its main skill and 5 to each skill
  it helps, the first set and the thousandth alike.
- **Levels were not linear, but not logarithmic either**: level L → L+1 cost
  50 × L XP, so a level grew with the **square root** of the work done.

What the body does: in the training records of 14,690 people over up to
6.8 years (Steele et al. 2022), strength rose about 30–50 % in the first
year and reached only about 50–60 % above the start after six. The authors
fit a straight line on a logarithmic time scale. Most of the gain comes in
year one.

With about 10 sets a week in one skill (helper and record XP left out), the
v2 curve gave level 14 after one year and level 35 after six: more than
half of the levels came **after** the first year. That is the opposite of
the body.

## Decision

**XP per set stays flat. The level curve becomes logarithmic:** each level
costs **20 % more** than the one before, starting at 50 XP.

- Cost of level L → L+1 = 50 × 1.2^(L−1), **rounded to a whole XP**:
  50, 60, 72, 86, 104, 124, 149, 179, 215, 258 …
- XP to reach a level = the sum of the costs below it.
- Two numbers in the balance table: `levelCost = 50`, `levelGrowth = 1.2`.
- The balance table's version goes from 2 to **3**. Levels are derived from
  the log (ADR-014), so every user's levels are recalculated and the app
  says once: "Game rules updated — levels recalculated".

| | v2 (50 × L) | v3 (+20 % a level) |
|---|---|---|
| XP to reach level 5 | 500 | 268 |
| XP to reach level 10 | 2,250 | 1,039 |
| XP to reach level 20 | 9,500 | 7,736 |
| XP to reach level 30 | 21,750 | 49,202 |
| Level after 3 months\* | 7 | 11 |
| Level after 1 year\* | 14 | 17 |
| Level after 6 years\* | 35 | 27 |
| Share of the 6-year levels won in year 1 | about 40 % | about 60 % |

\* *about 10 sets a week in one skill = 100 XP a week; analysis, not a
measurement.*

Nothing else in the game changes: XP values, decay, floor, comeback bonus,
pauses, quest, tokens and streak are as in ADR-022. Decay and the floor
work on XP, not on levels, so they need no new rule.

## Consequences

- Levels now follow the shape of real progress: quick at the start, slow
  for a veteran. A beginner reaches level 10 in under half the work.
- **Existing levels change once.** With less than about two years of
  training in a skill the level goes **up**; beyond that it goes **down**.
  No XP is lost: it is the same XP read on a new scale.
- A veteran levels up rarely: around level 27 one level of one skill is
  more than a year of sets. The eight skills level separately, so the total
  level still moves more often. "Sets to next level" stays honest about it.
- Decay costs a veteran fewer levels than before, and a beginner more:
  the same share of XP is fewer high levels and more low ones.
- XP is still a count of work done. Real strength is shown where it always
  was: the strength trend and records in the skill detail and in Progress.
- The level table is no longer a closed formula (rounded costs are summed).
  It is still one pure function and two numbers.

## Alternatives considered

- **Keep 50 × L (square root)** — already slows down, but more than half of
  the levels come after year one; the owner asked for the body's shape.
- **Less XP per set as the lifter advances** — a veteran's set is as much
  work as a beginner's, and a session that gives almost nothing does not
  motivate. Feedback about competence should stay readable ("N sets to next
  level").
- **A steeper or flatter growth (15 %, 25 %)** — the first-year share is
  about 60 % for all three. 25 % leaves a veteran almost without levels;
  15 % gives higher numbers with the same shape. 20 % is the plain middle.
- **Exact costs, not rounded** — fractions of an XP on screen ("86.4 XP").
- **Levels from measured strength (e1RM)** — not every skill has a lift
  (Stamina, Mobility), and it would reward heavy singles over steady work.

## Sources

- Owner request and decision, 2026-12-14
- Steele J. et al. (2022), *Long-term time-course of strength adaptation to
  minimal dose resistance training*, Research Quarterly for Exercise and
  Sport 94(4): <https://sportrxiv.org/index.php/server/preprint/view/69>
- ADR-014, ADR-022, arc42 §8.6, [feature-research-2.md](../research/feature-research-2.md) (the v2 analysis of 50 × L)

# ADR-038: "Just one exercise", and no exercise planned twice in a day

- **Status:** Accepted
- **Date:** 2026-12-13
- **Deciders:** owner
- **Supersedes:** — (extends ADR-013, ADR-031)

## Context

Two things came up in daily use (owner, 2026-12-13):

1. *"If say I'm studying or just don't feel like doing anything or just want
   to do one exercise. I want to be able to have an option with that."* The
   smallest plan Train now could build was a 15-minute cramming session:
   three compound moves, a warm-up and a stretch. On a day like that the
   choice was a whole session or nothing.
2. *"I click on train, 15 minutes with chair and dumbbell, it is always
   recommending me the box squat, even though I already did it today."* The
   planner is a pure function of the log and the answers (ADR-013), and the
   score (ADR-031) does not look at what was done today. Same answers on the
   same day gave the same plan.

## Decision

**A fifth situation, `one` ("Just one exercise").** It is a card on the time
step, because its length is fixed and is not an answer. It goes straight to
"What's nearby?" and then to a plan with one exercise:

- 2 sets, a short warm-up (one easy round of the same move), no stretch
  block, no increases — 5 to 8 minutes.
- The movement (squat, push, pull, hinge, lunge, core) **trained longest
  ago** is picked; one never logged comes first. Within the movement the
  usual order holds: safety filters, then the score.
- With a sport day today or tomorrow, leg movements come last.
- **Swap** offers the other movements too, so the user can choose the one
  exercise. Everything offered passes the safety filter.
- The session is saved with kind `single`, not `strength`. It does not move
  the A/B rotation, does not tick a planned strength session in the week or
  the quest, and does not cause "strength yesterday: 2 sets". Its sets
  count like any other sets (volume, XP, records). **Confirmed by the
  owner, 2026-12-13:** a one-exercise session does not count as one of the
  week's strength sessions and keeps its own kind, `single`.

**An exercise with a set logged today is not planned again that day.** This
holds for normal, cramming and one-exercise plans, for the main picks and
the added accessories:

- The next best exercise of the same movement takes its place. If the
  movement has none, the movement is left out.
- The plan says so in a note: "Already done today, so not planned again:
  Box squat."
- If nothing else fits at all, the plan repeats rather than come back
  empty, and says that it does.
- It is a preference, placed **after** the safety filters: it can never put
  a filtered exercise into a plan.
- The warm-up before a sport and the recovery plan are not changed: a
  second warm-up or a second walk is the same warm-up or walk.
- A manual **Swap** may still pick an exercise done today. That is the
  user's choice, not the planner's.

`buildSession()` stays a pure function: "done today" is read from the log
and `today`, both already parameters.

## Consequences

- A second plan on the same day is different from the first without any
  stored state, and a deleted set frees its exercise again.
- A low day has an option that takes under ten minutes, so the answer is less
  often "skip". Doing it several times in a day walks through the
  movements, one each.
- One-exercise days do not progress loads. A user who only ever trains this
  way stands still; the option is meant for the odd day.
- Because a `single` session is not a strength session, a week of only
  one-exercise days leaves the weekly strength sessions open. That is
  intended: one exercise is not a session.
- A new session kind and a new situation value appear in the log. Older
  app versions show such a session by its title and ignore the kind.
- With little equipment the same movement can run out (one pull exercise
  nearby): the second plan of the day is then shorter.

## Alternatives considered

- **A "5 min" time card** — time is not what the user is choosing; a
  5-minute plan with a warm-up and a stretch block leaves no room for work.
- **A fifth card on the situation step** — it would come after a time
  question whose answer is then ignored.
- **Lower the score of exercises done today** — a penalty can be outvoted
  by the other criteria; the owner's request is a rule, not a preference
  weight.
- **Leave out the whole movement once it was trained today** — stricter
  than asked, and with home equipment it empties short plans.
- **Count a one-exercise session as strength** — the weekly quest could be
  met with three sets of one exercise. Put to the owner and turned down
  (2026-12-13).

## Sources

- Owner request, 2026-12-13
- Owner decision, 2026-12-13: kind `single`, not a weekly strength session
- ADR-013, ADR-031, arc42 §8.5 (P3, P5), UI spec TN-1, TN-4, TN-6, TN-7

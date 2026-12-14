# ADR-037: A form check per exercise — numbered points on the picture, plus form pictures

- **Status:** Proposed
- **Date:** 2026-12-13
- **Deciders:** owner
- **Supersedes:** — (extends ADR-025, ADR-032)

## Context

The how-to pictures (ADR-025) show what an exercise is: a side view, start
pose → end pose. They do not show how to hold the body. The owner,
2026-12-13: *"the picture shows what the exercise is without the proper
form. A serious source of possible injury"* — is the back flat or rounded,
how far apart are the legs, how do the feet stand, what must be tight. A
side view cannot show stance width or foot angle at all, and the three cues
per exercise mostly describe the movement. Eight exercises (the Romanian
deadlift among them) have no picture.

## Decision

Give every exercise a **form check**: 4–6 points in `data/exercises.json`
(`form`), each with a body part (*Back, Stance, Feet, Knees, Tighten…*), how
it should be, and the usual mistake to avoid. Where a how-to picture exists,
each point has a position on it and the app draws a **numbered dot** there;
the same numbers head the list under the picture. The dots are drawn by the
app, not painted into the picture, so one set serves the man and the woman
picture and the text stays exact.

Add two optional picture kinds per exercise, shown under *Form check* when
the file exists: `-form` (front view: stance, feet, knees) and `-avoid`
(the mistake next to the right way). They are made with ChatGPT like all
other pictures; the list and prompts are in
`assets/exercises/FORM-PICTURES.md`.

## Consequences

- Every exercise, also the eight without a picture, now says how the back,
  feet and knees should be and what to tighten. A test requires it.
- The dots depend on the picture: a redone picture needs its positions
  checked (they were placed and checked on all 21 man and woman pictures).
- Up to two more pictures per exercise and character to generate and check.
  Until then stance width and foot angle are text only.
- The form texts are general coaching advice, not medical advice; pain rules
  and body limits (ADR-026) still decide what is in a plan.
- The clip (start ↔ end flip) has no dots.
- **Added 2026-12-13: what you should feel.** A picture cannot show a
  feeling either. Each exercise also carries `feel` (what a good rep feels
  like, and where) and `notFeel` (a feeling that means something is off, with
  its fix). They show under the form check. Each line has a source in
  `docs/research/exercise-sensations.md`; where no study exists the text says
  it is a trainers' rule. A test requires both lists.

## Alternatives considered

- **Text painted into the pictures by ChatGPT** — AI images misspell text,
  and every wording change would need a new picture.
- **Code-drawn form diagrams** — the owner rejected code-drawn figures (ADR-024).
- **Only more cues** — the owner asked for pictures; text alone is what failed.

## Sources

- Owner request, 2026-12-13
- ADR-025, ADR-032, `assets/exercises/FORM-PICTURES.md`

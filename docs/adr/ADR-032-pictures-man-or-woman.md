# ADR-032: Exercise and stretch pictures in a man and a woman version

- **Status:** Proposed
- **Date:** 2026-12-02
- **Deciders:** owner
- **Supersedes:** — (extends ADR-025)

## Context

Two people use IronLog: the owner and a partner with her own goals
(Vision persona). Every how-to picture so far shows one character, a man.
The owner asked for "the stretches and a woman's variation". The 24
stretches had no pictures at all, and the four prehab moves added for
F28 had none either.

## Decision

Make every how-to picture in **two versions with identical poses**: the
existing man and an original woman in the same style and colours (dark-navy
hair in a high ponytail, white headband, red t-shirt, navy leggings, white
sneakers). Each woman picture is generated **from the man's picture** (pose
reference) plus her first picture (colour reference), so the two versions
only differ in the character. A setting **Settings → Look → Exercise
pictures: Man / Woman** picks which one the app shows everywhere (plan,
session, how-to sheet, stretch player). Muscle diagrams stay shared: they
are diagrams, not a person.

## Consequences

- Each person sees a character like them; poses, props and arrows match, so
  form cues read the same either way.
- Every new exercise or stretch now needs **two** pictures (and two clips).
- 67 more pictures and 25 more clips in git (≈ 10 MB; `assets/exercises/`
  is now ≈ 17 MB). Still below the ~50 MB point where ADR-025 says to
  revisit Git LFS.
- **New risk: colour drift.** Generating pictures one after another in one
  chat let the woman's hair and leggings slowly turn purple (measured:
  12 of 22 pictures). Fixed by attaching her first picture as a colour
  reference to every request and checking each result's share of purple
  vs navy pixels; anything over 40 % purple is redone. The check stays part
  of the recipe in `assets/exercises/CREDITS.md`.
- One stretch, the sleeper stretch, has no picture: ChatGPT drew the arm
  wrong three times. It keeps its text instructions.

## Alternatives considered

- **One neutral character** (no clear gender) — the owner asked for a
  woman's version, and a neutral figure loses the friendly anime look the
  owner chose in ADR-025.
- **Only the woman for the partner's account, chosen at sign-up** — a
  setting is simpler and works without accounts (v0.2–v0.4).
- **Ask in first run** — first left for later. Added 2026-12-04 as a
  Man / Woman switch under the welcome picture (no extra step); the
  setting in Settings stays.

## Sources

- ADR-025 (pictures from ChatGPT), `assets/exercises/CREDITS.md`
- `docs/01_Vision.md` (persona: owner + partner)
- Owner request, 2026-12-02: "use chatgpt to generate more assets. Including the stretches and womans variation"

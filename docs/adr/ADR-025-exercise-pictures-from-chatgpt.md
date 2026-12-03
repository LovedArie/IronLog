# ADR-025: Exercise pictures generated with ChatGPT (anime character + muscle diagram)

- **Status:** Accepted
- **Date:** 2026-11-23
- **Deciders:** owner
- **Supersedes:** ADR-024 (code-drawn pictures)

## Context

Every exercise needs a **how** picture and a **muscles** picture (ADR-024
context). The first try was code-drawn pictures (simple, then anime style). The
owner tried them and said: *"no, I don't like it. use chatgpt"* — then asked
for the muscle picture as an anatomy view, not the character, and for videos.

## Decision

- **How:** one ChatGPT image per exercise: an original anime-style character
  (fixed description, same chat for consistency), side view, start pose →
  end pose with an arrow. 1200 × 800 JPEG.
- **Muscles:** one ChatGPT image per exercise: a flat grey front/back muscle
  diagram (one shared base), main muscles dark blue, helpers light blue.
  ChatGPT drew them red/orange; they were recoloured locally to the design
  system's blue (`#2F5BD0` / `#8FAAF0`) because red vs orange fails the UI
  research's colour-blind check (`docs/research/ui-research.md`, design
  system v1). Dark vs light of one hue passes.
- **Videos:** OpenAI's video tool (Sora) closed its app and web on 2026-04-26 (announced 2026-03-24) and
  ChatGPT offers no video option on this account. Short clips are made from
  the two pictures with ffmpeg (start ↔ end pose flip at the exercise's tempo,
  then the muscle diagram with the muscle names). See backlog F23.
- Files live in `assets/exercises/` with `exercises.json` and a provenance
  file (`CREDITS.md`: tool, date, prompts, checks).

## Consequences

- Motivating, consistent art the owner likes; realistic enough to read form.
- Every image must be **checked by eye** (form, fingers, right muscles) — AI
  images of people often contain errors. Done for the first 32 images.
- Still pictures, not motion: the clips flip between two poses.
- Adding an exercise = two prompts + a check + one `exercises.json` line;
  someone must run ChatGPT in the owner's browser.
- ChatGPT's content filter refused the plank and dead-bug diagrams (false
  positives); those two use the text legend until resolved.
- Assets are binary files in git (~3 MB for 32 images). Fine at this size;
  revisit (Git LFS) past ~50 MB.
- The UI prototype shows the real files (plan thumbnail, session card with
  the clip, how-to sheet); the code-drawn pictures were removed from it.

See also: ADR-032 (a woman version of every how-to picture, plus the
stretches and prehab moves).

## Alternatives considered

- **Code-drawn pictures (ADR-024)** — owner rejected the look.
- **Licensed photo/GIF packs** — unclear licences (research round 2, §E3).
- **Other AI video tools** (e.g. Google Veo, Runway) — not on the owner's
  accounts; revisit if the owner wants real motion later.

## Sources

- docs/adr/ADR-024-exercise-pictures-drawn-by-code.md
- assets/exercises/CREDITS.md
- OpenAI Help Center, "What to know about the Sora discontinuation": app and web closed 2026-04-26, API ends 2026-09-24 — https://help.openai.com/en/articles/20001152-what-to-know-about-the-sora-discontinuation
- AP (via OPB), 2026-03-24: OpenAI announces the end of Sora — https://www.opb.org/article/2026/03/24/openai-pulls-the-plug-on-sora-the-viral-ai-video-app-that-sparked-deepfake-concerns

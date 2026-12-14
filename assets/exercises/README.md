# Exercise pictures

Two pictures and one clip per exercise ([ADR-025](../../docs/adr/ADR-025-exercise-pictures-from-chatgpt.md); rules in [arc42 §8.16](../../docs/arc42.md#816-exercise-pictures)):

| File | Shows |
|---|---|
| `ironlog-<id>-how.jpg` | **How**: the IronLog character in side view, start pose → end pose |
| `ironlog-<id>-muscles.jpg` | **Muscles**: front + back muscle diagram; main muscles dark blue, helpers light blue |
| `clips/ironlog-<id>-clip.mp4` | **Clip** (~7 s, 720 × 960): start ↔ end pose twice, then the muscles with their names. Built by `tools/make_clips.py` |
| `ironlog-<id>-how-woman.jpg`, `clips/ironlog-<id>-clip-woman.mp4` | The same picture and clip with the woman (same pose; [ADR-032](../../docs/adr/ADR-032-pictures-man-or-woman.md)) |
| `ironlog-stretch-<id>-how.jpg`, `…-how-woman.jpg` | **Stretch**: one hold pose (the open book shows start → end). Cat-cow and the hip flexor use the exercise pictures |
| `ironlog-<id>-form.jpg`, `ironlog-<id>-avoid.jpg` (+ `-woman`) | **Form**: front view (stance, feet, knees) and the usual mistake next to the right way ([ADR-037](../../docs/adr/ADR-037-form-check-on-pictures.md)). None made yet: list and prompts in [FORM-PICTURES.md](FORM-PICTURES.md) |

`ironlog-muscles-base.jpg` is the plain grey diagram every muscle picture
was coloured from — paste it into a new ChatGPT chat to make more that match.

`exercises.json` lists every exercise with its two files and its muscles.
The app shows the muscle names as text too (never colour alone).

All images: 1200 × 800 JPEG, made with ChatGPT image generation on
2026-11-23 (batch 1) and 2026-12-02 (batch 2: stretches, prehab moves, the
woman) and checked by eye for form and anatomy errors. How they were
made, and how to make more that match: [CREDITS.md](CREDITS.md).

The numbered dots on a how-to picture are not in the file: the app draws
them from the `form` list in `data/exercises.json`.

## Missing

| Exercise | Missing | Why |
|---|---|---|
| Plank, Dead bug | muscle diagram | ChatGPT's content filter refused these two (false positive on the body diagram). Owner to decide: retry later, or use the app's text legend only |
| Single-leg balance, Slow step-down, Side plank, Bird dog | muscle diagram | Not made yet (batch 2 did the how-to pictures); the app shows the muscle names |
| Romanian deadlift, Bulgarian split squat, DB overhead press, Squat jump, Glute bridge, Lateral raise, DB curl, Overhead triceps extension | woman version, muscle diagram | Batch 3 (2026-12-13) made the man's how-to picture; the app shows the man's picture and the muscle names |
| DB row, Goblet squat | woman version in the new pose | The man's picture was redone on 2026-12-13 for form (flat back); hers still shows the old pose |
| Slow step-down | woman version in the new pose | The man's picture was redone on 2026-12-13 as a side view (it was a front view with the knee falling inward); hers is still the old one |
| Sleeper stretch | picture | ChatGPT drew the arm wrong three times; the app shows the text instructions |

## Adding an exercise

1. In the ChatGPT chat "Create Box Squat Image", ask for the next exercise
   with the same wording as the others (see CREDITS.md).
2. In the chat "Edit Muscle Diagram", ask for the new muscle colours.
3. Check both pictures (form, fingers, right muscles), save as
   `ironlog-<id>-how.jpg` / `ironlog-<id>-muscles.jpg` (1200 × 800), add a
   line to `exercises.json` and the step labels to `STEPS` in
   `tools/make_clips.py`.
4. Run `python3 tools/make_clips.py assets/exercises assets/exercises/clips <id>`.

# Credits and provenance — exercise pictures

| Field | Value |
|---|---|
| Made with | ChatGPT image generation (OpenAI), the owner's account |
| Date | 2026-11-23 |
| Made by | The owner, in the owner's Chrome |
| Rights | OpenAI's Terms of Use (effective 2026-01-01) say the user owns Output, and OpenAI assigns its rights in it, *if any*, to the user (not to other users' look-alike output). Re-check if the terms change — https://openai.com/policies/terms-of-use/ |
| Checked | Every image checked by eye for form errors, extra limbs/fingers and wrong muscles before saving |
| Format | Downscaled in the browser to 1200 × 800 JPEG (quality 0.88) |

## How pictures — character prompt (first message, then "same character")

> Style: Japanese anime illustration, clean confident line art, cel shading,
> bright friendly colors, plain off-white background, no text, no logos.
> Character (keep him exactly the same in every future image): an original
> young athletic man, lean build, short spiky dark-navy hair, white headband,
> red t-shirt, navy shorts, white sneakers.

Each exercise then: *"Next exercise, same character, same style, same
layout (two side views facing right, arrow between). EXERCISE: LEFT = start
pose … RIGHT = end pose … Anatomy must be correct. No text. Landscape 3:2."*
Only these template prompts are saved; the per-exercise pose wording was
not. Exercises were made in `exercises.json` order. Key form points
asked for: shins fairly vertical (squats, lunge — a knee-friendly choice for
users on a knee stage, **not** a general rule: knees past toes is normal for
most people, Fry et al. 2003), flat back
(rows), straight body line (push-up, plank, ring row), lower back on the mat
(dead bug), knees not locked (leg press).

**Form reference (2026-12-13):** the form each picture must show is now written down, one row per exercise, in [docs/research/exercise-form.md](../../docs/research/exercise-form.md). Check new pictures against it.

## Muscle diagrams — base prompt

> A muscle diagram for a fitness app, in the clean flat style fitness apps
> use. A stylized athletic human body silhouette, FRONT view left and BACK
> view right, divided into the major muscle groups with anatomically correct
> shapes, separated by thin white lines. A simple diagram, not a realistic
> person. ALL muscle groups light grey. Plain white background. No text.

Each exercise then: *"Start again from the GREY diagram, identical. Color
ONLY: MAIN in bright red = … HELPERS in orange = … All other muscle groups
stay light grey. No text."*

**Recoloured afterwards:** red → `#2F5BD0` (dark blue, main) and orange →
`#8FAAF0` (light blue, helpers), by hue, keeping the white lines, so the
diagrams follow the design system's colour-blind rule (one hue, dark vs
light). New diagrams: generate in red/orange as above, then run the same
recolour (hue < 15° or > 340° → main; 15–50° → helper).

An earlier realistic skin-off anatomy chart was dropped: ChatGPT's content
filter refused most edits of it. Three diagrams (cat-cow, hip flexor,
walk) were made in a second chat from a pasted copy of the same diagram.
Reverse lunge, step-up and leg press share one diagram (same muscles).

## Batch 2 (2026-12-02): stretches, prehab moves, the woman

Same tool, account and checks as above, in the owner's Chrome.
25 + 42 images, each checked by eye.

**Stretches (man)** — in the first chat ("Create Box Squat Image"), one
message each:

> Next asset, same character, same style, plain off-white background, no
> text. A STRETCH: ONE pose only, centered, the whole body visible.
> *STRETCH NAME, view: pose…* Gentle, safe, correct form. Anatomy must be
> correct: two arms, two legs, five fingers per hand. Landscape 3:2.

Floor stretches add "on a simple light-grey exercise mat"; the open book
uses the two-pose layout. Cat-cow and the kneeling hip flexor reuse the
exercise pictures. Redone once with more exact wording: figure-four (the
bottom foot stayed on the mat), wrist flexor and extensor (looked the same
from the side → front close-ups showing the palm / the back of the hand),
child's pose side reach (reach not visible → top-down view). **Sleeper
stretch: no picture** — three tries, the forearm never pointed up.

**Prehab moves (man)** — the exercise template ("Next exercise, same
character, same style, same layout…") for single-leg balance, slow
step-down, side plank and bird dog.

**The woman** — a new chat. First message, with the man's box-squat
picture attached:

> Create an image for a fitness app. Style: exactly the same Japanese anime
> illustration style as the attached picture … Character (keep her exactly
> the same in every future image): an original young athletic woman, lean
> build, dark-navy hair in a high ponytail, white headband, red t-shirt,
> navy leggings, white sneakers. Recreate the attached picture exactly, with
> the same exercise, the same poses, the same layout, the same camera angle,
> the same props and the same arrow, but with this woman instead of the man.

**Colour drift and the fix.** Asking "next one" in the same chat let her
hair and leggings turn purple, one picture at a time (12 of 22). The
recipe that works: every message attaches **two** pictures — the man's
picture (pose) and her box-squat picture (colours) — and says:

> Recreate the FIRST attached picture exactly (same exercise, same poses,
> layout, camera angle, props and arrows), but with the woman from the
> SECOND attached picture instead of the man. Keep her exactly like the
> second picture: same face, DARK NAVY hair in a high ponytail (not
> purple), white headband, red t-shirt, NAVY BLUE leggings (not purple),
> white sneakers. …

Each result is checked automatically: the share of purple vs navy pixels,
minus the same share in the man's picture (some mats are purple). Over
25 points more → one retry ("Her hair and leggings came out purple…").

**Files:** `ironlog-<id>-how-woman.jpg`, `ironlog-stretch-<id>-how.jpg`,
`ironlog-stretch-<id>-how-woman.jpg`; clips `clips/ironlog-<id>-clip-woman.mp4`
from `tools/make_clips.py --woman`.

## Batch 3 (2026-12-13): form redos and the 8 exercises without a picture

Same tool, made by the owner (free plan), prompts in
[FORM-PICTURES.md](FORM-PICTURES.md). Man only so far: the DB row and goblet
squat redone for form, and new how-to pictures for the Romanian deadlift,
Bulgarian split squat, DB overhead press, squat jump, glute bridge, lateral
raise, DB curl and overhead triceps extension. Downloaded as 1536 × 1024 PNG,
resized to 1200 × 800 JPEG (quality 88). This batch differs a little from the
earlier ones: brighter blue hair and shorts, white socks, a single grey arrow
(`tools/make_clips.py` tells the arrows apart). The slow step-down was redone
too, as a side view instead of the earlier front view; its front-view redo
tries were rejected for form and not saved here.

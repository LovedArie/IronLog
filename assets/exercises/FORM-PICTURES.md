# Form pictures — what to generate

The how-to pictures show **what the exercise is** (side view, start → end).
They do not show **how to hold the body**: how wide the feet are, where the
toes point, whether the back is flat or rounded
([ADR-037](../../docs/adr/ADR-037-form-check-on-pictures.md)).
The app now has the form check as text with numbered dots on the picture.
The pictures below are still missing unless marked; the app shows each one as
soon as the file exists (no code change).

| File | Shows | Where in the app |
|---|---|---|
| `ironlog-<id>-form.jpg` (+ `-form-woman.jpg`) | **Front view** (or the view named below): stance width, foot angle, knees | How-to, under *Form check* |
| `ironlog-<id>-avoid.jpg` (+ `-avoid-woman.jpg`) | LEFT the usual mistake, RIGHT the right way | How-to, under *Form check* |
| `ironlog-<id>-how.jpg` (+ `-how-woman.jpg`) | The 8 exercises that had no picture at all (man version made 2026-12-13) | Everywhere |

Same recipe as [CREDITS.md](CREDITS.md): the chat "Create Box Squat Image",
same character, 1200 × 800 JPEG, checked by eye; the woman from the man's
picture plus her colour reference.

## Prompts

**Form (front view):**

> Next asset, same character, same style, plain off-white background, no
> text. FORM PICTURE of EXERCISE: ONE pose, seen from the FRONT, whole body
> visible, feet clearly visible on the floor. *POSE*. Anatomy must be
> correct: two arms, two legs, five fingers per hand. Landscape 3:2.

**Avoid (mistake → right):**

> Next asset, same character, same style, plain off-white background, no
> text. TWO side views of the same moment of EXERCISE. LEFT = the MISTAKE:
> *MISTAKE*, with a red cross above it. RIGHT = CORRECT: *CORRECT*, with a
> green tick above it. Make the difference easy to see. Anatomy must be
> correct. Landscape 3:2.

**How (the 8 without a picture):** the exercise template in CREDITS.md.

## Order of work

The free ChatGPT plan makes only a few pictures a day, so the order matters.
Each man picture is followed by its woman version (CREDITS.md recipe).

1. **Slow step-down, man: done** (2026-12-13). The how-to picture is a **side view** now (it was
   a front view), redone once more so the free leg is straight and only its heel taps the floor.
   Small flaw left: in the start pose the free foot floats forward at step height. The DB row and
   goblet squat are redone too.
2. **Woman versions** of the 2026-12-13 pictures: DB row and goblet squat (hers still show the old
   poses, so their dots have their own positions, `atWoman`, until then) and the 8 new exercises.
3. **`-avoid` pictures, man: the first table is in** (2026-12-13, all ten). The leg press,
   split squat and reverse lunge were redone the same day with a bigger difference (the two
   lunges as front views; the reverse lunge twice more, until the knee of the mistake side
   leaned inward of the foot, as the text says).
4. **`-form` pictures, man: 14 are in** (2026-12-13): `rdl`, `boxsquat`, `goblet`, `splitsquat`,
   `revlunge`, `legpress`, `ohp`, `dbbench`, `jumpsquat`, `pushup`, `stepup`, `stepdown`, `bridge`,
   `wallsit`.
   - `stepdown` is the front view the side-view how-to picture cannot give: knee over the middle
     toes, hips level, heel tap. Small flaw: the bent leg looks a little like a step-up.
   - `pushup` and `ohp` were redone the same day: the push-up from above with the elbows tucked
     about 45° and the fingers forward (the first try had them straight out to the sides); the
     overhead press as a three-quarter view, which shows the elbows in front of the body.
   - Small differences from the text: `rdl`, `goblet` and `wallsit` stand a little wider than
     the text says; `goblet` squats deeper than the how-to picture; `wallsit` has the toes
     turned out a little.
5. The woman versions of the `-avoid` and `-form` pictures.
6. The rest of the second table, the same way.

### Redo prompts (in the chat "Create Box Squat Image")

> Redo the DB ROW picture, same character, same style, same layout (two side
> views facing right, arrow between), no text. One hand and the same-side
> knee on a flat bench, other foot on the floor. In BOTH poses the back is
> FLAT like a table from hips to head, NOT rounded, NOT humped; the neck is
> in line with the back and the eyes look DOWN at the floor just ahead of the
> bench, the head is NOT lifted; shoulders level, chest facing the floor.
> LEFT = start: arm hanging straight down with the dumbbell. RIGHT = end:
> elbow pulled back to the hip, dumbbell beside the ribs. Anatomy must be
> correct. Landscape 3:2.

> Redo the GOBLET SQUAT picture, same character, same style, same layout
> (two side views facing right, arrow between), no text. LEFT = start:
> standing tall, one dumbbell held vertically against the chest. RIGHT = end:
> squat with the thighs about parallel to the floor, NOT deeper; the back is
> FLAT and long from hips to head with the chest up, the lower back is NOT
> rounded and the pelvis is NOT tucked under; heels flat on the floor, knees
> over the toes, elbows inside the knees. Anatomy must be correct.
> Landscape 3:2.

> Redo the SLOW STEP-DOWN picture, same character, same style, same layout
> (two SIDE views facing right, arrow between), no text. A low step, about
> 15 cm. LEFT = start: standing tall on the step on one leg, the other foot
> in the air in front of the step, hands on hips. RIGHT = end: the standing
> knee bent, hips back, the other heel just touching the floor in front of
> the step; the standing heel stays down on the step. Body upright with a
> small lean forward from the hips. Anatomy must be correct. Landscape 3:2.

(The step-down was a front view until 2026-12-13. Three front-view tries kept
drawing the standing knee wrong, so the how-to picture is now a side view,
like the other exercises. The woman's picture is still the old one.)

After each redo: check the dots (last section) and rebuild the clip with
`tools/make_clips.py`.

## First: the lifts where a wrong back or knee position can injure

| Exercise (`id`) | how | form (front view pose) | avoid (mistake → correct) |
|---|---|---|---|
| Romanian deadlift (`rdl`) | have (2026-12-13; woman version missing) | feet hip-width, toes straight ahead, dumbbells in front of the thighs | back rounded like a hump, dumbbells away from the legs → back flat from head to tailbone, dumbbells touching the legs |
| Box squat (`boxsquat`) | have | bottom of the squat: feet shoulder-width, toes turned out about 20°, knees over the toes | lower back rounded and knees falling inward → back flat, chest up |
| Goblet squat (`goblet`) | redone 2026-12-13 (woman version still the old pose) | bottom of the squat: feet shoulder-width, toes out about 20°, elbows inside the knees, heels down | heels lifted and lower back tucked under → heels down, back flat |
| DB row (`dbrow`) | redone 2026-12-13 (woman version still the old pose) | — | back humped, shoulder twisted open → back flat, shoulders level |
| Bulgarian split squat (`splitsquat`) | have (2026-12-13; woman version missing) | feet hip-width apart side to side, front knee over the middle toes | front knee falling inward → knee over the toes |
| Reverse lunge (`revlunge`) | have | bottom of the lunge: feet on two rails hip-width apart, front knee over the foot | feet in one line, front knee falling inward → feet hip-width, knee over the foot |
| Leg press (`legpress`) | have | view from behind the seat: feet hip- to shoulder-width in the middle of the plate, toes slightly out | hips curled up off the pad, lower back round → hips and lower back flat on the pad |
| DB overhead press (`ohp`) | have (2026-12-13; woman version missing) | feet hip-width, elbows a little in front of the body, wrists above the elbows | leaning back with an arched lower back → ribs down, body straight |
| DB bench press (`dbbench`) | have | view from ABOVE: elbows about 45–60° from the sides (an arrow, not a T), feet flat | elbows flared straight out like a T → elbows at about 45° |
| Squat jump (`jumpsquat`) | have (2026-12-13; woman version missing) | landing: feet hip- to shoulder-width, knees over the toes | landing with the knees knocked inward → knees over the toes |

## Then

| Exercise (`id`) | how | form | avoid (mistake → correct) |
|---|---|---|---|
| Push-up (`pushup`) | have | view from above: hands just wider than the shoulders, elbows about 45° | hips sagging → one straight line |
| Plank (`plank`) | have | — | hips sagging, lower back hollow → straight line, glutes tight |
| Ring row (`ringrow`) | have | — | hips sagging, shoulders shrugged → straight line, shoulders down |
| Cable row (`cablerow`) | have | — | back rounded forward → sitting tall, chest up |
| Band row (`bandrow`) | have | — | leaning back, shoulders shrugged → standing tall, shoulders down |
| Low step-up (`stepup`) | have | whole foot on the step, knee over the middle toes, hips level | knee falling inward → knee over the toes |
| Slow step-down (`stepdown`) | redone 2026-12-13 as a side view (was a front view with the knee falling inward; the front-view tries were rejected and are not in the repo). Woman version still the old picture | have (2026-12-13; woman version missing): front view, standing knee over the middle toes, hips level | knee collapsing inward, hip dropping → knee over the toes, hips level |
| Glute bridge (`bridge`) | have (2026-12-13; woman version missing) | view from the feet: feet and knees hip-width apart | lower back arched high → ribs down, straight line |
| Dead bug (`deadbug`) | have | — | lower back arched off the mat → lower back on the mat |
| Bird dog (`birddog`) | have | — | leg kicked high, lower back sagging → leg at hip height, back flat |
| Side plank (`sideplank`) | have | — | hips sagging to the floor → straight line |
| Wall sit (`wallsit`) | have | feet hip-width, toes straight ahead, knees over the ankles | — |
| Lateral raise (`latraise`) | have (2026-12-13; woman version missing) | — | shoulders shrugged, hands above the shoulders → shoulders down, hands at shoulder height |
| DB curl (`curl`) | have (2026-12-13; woman version missing) | — | leaning back, elbows forward → standing tall, elbows at the sides |
| Overhead triceps extension (`triext`) | have (2026-12-13; woman version missing) | — | lower back arched, elbows flared → ribs down, elbows close to the head |

## After saving a picture

- `-form` / `-avoid`: nothing more to do; rebuild (the web build lists the files at build time).
- A new `-how` picture: add the exercise to `exercises.json` here, the steps to `tools/make_clips.py`, and
  the dot positions to the exercise's `form` list in `data/exercises.json`
  (`"at": [x, y]` in percent of the picture's width and height; a point without `at` gets no dot).
- A redone `-how` picture (DB row, goblet squat, slow step-down): check that the dots still sit on the right body parts.

## Found in the audit of 2026-12-13

Full list: [docs/research/exercise-form.md §7](../../docs/research/exercise-form.md#7-audit-every-exercise-2026-12-13).

- **Slow step-down** has two more faults than the knee: the free foot stands flat on the floor carrying weight, and one foot hangs off the step at the start. Ask for the free heel to only tap the floor.
- **Goblet squat**: ask for thighs level with the floor, not deeper, and the chest up.
- **Small faults, fix when the picture is next redone:** wall sit (hands rest on the knees: ask for arms crossed or at the sides) · leg press (start pose with legs locked: ask for knees slightly bent) · push-up and plank (head lifted: ask for eyes on the floor) · dead bug (head lifted: ask for the head resting on the mat) · hip flexor stretch (hollow lower back: ask for the tailbone tucked under and the body upright).
- **Woman pictures and dots:** the dots are placed on the man. They miss her body on box squat, DB row, band row and walk. The step-down woman is in a different pose, so all her dots are wrong: redo her with the man's new pose.

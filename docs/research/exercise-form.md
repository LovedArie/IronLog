# IronLog: Proper Exercise Form

> **What this is:** the form reference for every exercise in the catalog: back shape, feet, leg width, knees, what to brace, breathing. It is the checklist every exercise picture and every form cue is held against.
> **Read it when:** you add or change an exercise, a form cue, or an exercise picture.
> **Date:** 2026-12-13 · **Scope:** the 29 exercises in `data/exercises.json` (the four warm-up steps are left out). Stretches are not covered.
> **Builds on:** [ADR-025](../adr/ADR-025-exercise-pictures-from-chatgpt.md) (pictures), risk R-22 in the [Risk List](../05_RiskList.md), [`sex-differences-training.md`](sex-differences-training.md) §4 (knee).
> **Read this first:**
> - This is general training guidance for a hobby app. It is not medical advice. Pain during a movement, or a past injury, is a question for a physiotherapist or doctor.
> - **Most form rules are teaching convention, not proven injury prevention.** Each rule below says which one it is. Evidence grades: **Moderate**, **Weak**, **Convention** (professional bodies teach it; no study found).
> - Per-exercise details come from the exercise library of the American Council on Exercise (ACE), a body that certifies trainers. Its pages were read through a summarising tool. Only phrases in "quotes" are word for word.
> - PubMed and PMC blocked automated reading. Papers were read as abstracts. Two squat papers could not be read at all; see [Not read](#not-read).
> - *(analysis)* marks my own reasoning, with no source behind it.
> - Citations look like [[12]][r12]. Every one links to its source.

---

## Summary

- **Before this note, the project had no form documentation.** It had three short cues per exercise, one paragraph in `assets/exercises/CREDITS.md`, and risk R-22.
- **Back: neutral.** Neither rounded (convex) nor arched hard (concave). Keep the back's natural gentle curves and hold them still while the hips or arms move. See [§1](#1-the-back-neutral).
- **Feet: a little wider than the hips for squats, hip-width for most other standing work**, toes turned slightly out for squats, whole foot on the floor. See [§2](#2-feet-and-leg-width).
- **Knees: point the same way as the toes** (over the second toe). They may pass the toes. See [§3](#3-knees).
- **Brace: tighten the belly as if about to be poked, and keep breathing.** Breathe out on the hard part. See [§4](#4-bracing-and-breathing).
- **Every exercise was audited** (§7, §8). Of 21 pictures, 12 show the form, 6 have a small fault and **3 show a fault and need redoing**: goblet squat, DB row, slow step-down. Eight exercises have no picture. 19 of 21 are side views, so leg width, toe angle and knee direction are invisible.
- **The app's form points agreed with this note** apart from five wordings, now changed. See [§8](#8-audit-form-points-and-cues).
- **What each exercise should feel like** is in [`exercise-sensations.md`](exercise-sensations.md).

---

## 1. The back: neutral

**Neutral spine** = the back's natural standing shape: a small inward curve at the lower back, a small outward curve at the upper back.

| Shape | Looks like | Verdict |
|---|---|---|
| **Neutral** | Lower back gently hollow, chest open, head in line | ✓ The target for every loaded exercise here |
| **Rounded** (convex, flexed) | Lower back bulges out, tailbone tucks under, shoulders slump | ✗ Under load |
| **Over-arched** (concave, hyperextended) | Belly pushed forward, ribs flare up, deep hollow in the lower back | ✗ Under load |

"Flat back" in a cue means neutral. It does not mean pressing the curves out.

**The rule is: pick the neutral shape, then do not let it change during the rep.** The hips, knees and shoulders move. The spine holds still.

**Evidence: Weak to Moderate. The rule is kept as a cautious default.**

| Source | What | Finding |
|---|---|---|
| ACE exercise library [[1]][r1] [[5]][r5] [[14]][r14] [[21]][r21] | Technique pages | Flat or straight back on every loaded exercise. Bird dog: "position your spine in a neutral position" |
| Callaghan & McGill 2001 [[29]][r29] | Pig neck spine segments in a machine, tens of thousands of bends | Discs herniated under repeated bending with modest squeeze. More squeeze made it worse. **Animal tissue, not living people** |
| McGill 2010, narrative review [[30]][r30] | Core training | Recommends exercises that "spare the spine"; bird dog with the spine "neutral, not hyperextended". **Expert opinion** |
| Saraceni et al. 2020, systematic review with meta-analysis [[28]][r28] | Lifting with a bent lower back, and low back pain, in people | **Low-quality evidence that a more bent back when lifting is not a risk factor** for back pain. Studies with heavy loads are missing |

**What this means.** The lab studies and the trainer bodies say neutral. The one review in living people did not find that bending causes pain, but it had no heavy-load studies. Neutral costs nothing and is what trainers teach, so the app teaches neutral *(analysis)*. The app must not say that a rounded back "will" injure you.

**Exceptions in the catalog:**

- **Cat-cow** rounds and arches on purpose. It is unloaded and slow.
- **Dead bug, bench press, leg press, wall sit:** the back rests on a surface. The rule becomes "stay in contact with it".

---

## 2. Feet and leg width

Two reference widths, measured between the heels:

- **Hip-width**: feet under the hip joints, about a fist or two apart.
- **Shoulder-width**: outer edges of the feet under the shoulders.

| Movement | Width | Toes | Source |
|---|---|---|---|
| Squats (box, goblet) | Shoulder-width, or "slightly wider than hip-width" | "Turned slightly outwards" | ACE [[1]][r1] [[2]][r2] |
| Hinge (Romanian deadlift) | Hip-width | Forward | ACE [[5]][r5] |
| Glute bridge | Hip-width, feet flat | Forward | ACE [[3]][r3] |
| Lunge, split squat, step-up | Hip-width **sideways**, even when one foot is far behind | Forward | ACE [[7]][r7] [[9]][r9] |
| Standing arm work (press, raise, curl) | Hip-width or slightly wider; a split stance is fine | Forward | ACE [[13]][r13] [[17]][r17] |
| Jump and landing | Hip-width | Forward | ACE [[25]][r25] |

**Whole foot down.** Heels stay on the floor in squats and on the plate in the leg press [[24]][r24]. On a step, the whole foot is on the step [[9]][r9].

**Lunges are on two rails, not a tightrope.** Keeping the hip-width gap sideways gives balance. *(analysis; ACE gives the hip-width start [[7]][r7] but does not use this picture.)*

**Evidence: Weak. No single best squat stance exists.**

- Lorenzetti et al. 2018 [[27]][r27] measured 42 people in nine squat stances. Width and toe angle both changed hip and knee loads. The authors advise against the extremes: narrow with toes far out (42°), and wide with toes straight ahead.
- So the app shows a **moderate** stance with a **slight** toe turn. People differ in hip shape; a few centimetres either way is normal *(analysis)*.

---

## 3. Knees

| Rule | Evidence | Source |
|---|---|---|
| **The knee points where the toes point** ("over the second toe"). It does not fall inward | Convention for training. Weak as an injury predictor | ACE [[1]][r1] [[9]][r9]; see below |
| **Knees may travel past the toes** | Moderate (one small lab study) | Fry et al. 2003 [[26]][r26] |
| **Do not snap the knees locked** at the top of a leg press or a landing | Convention | ACE [[24]][r24] [[25]][r25] |

**Knee falling inward.** The picture is mixed, so the app's wording stays modest:

- Hewett et al. 2005 [[36]][r36] followed 205 women athletes. Inward knee motion and load on landing predicted later ACL (knee ligament) injury.
- Training programmes that include landing technique about halve ACL injuries (OR 0.5) [[34]][r34]. That tests whole programmes, not one cue.
- Romero-Franco et al. 2020 [[35]][r35] pooled 13 studies and 8,689 people. No single landing measure predicted knee injury.

**Knees past toes.** Fry et al. 2003 [[26]][r26] blocked the knees with a board. Hip torque rose from about 28 to about 303 N·m. They conclude that proper loading "may require the knees to move slightly past the toes". The app's "shins fairly vertical" pictures are a choice for users on a knee stage, **not** a general rule (already stated in `CREDITS.md`).

---

## 4. Bracing and breathing

**Brace** = tighten the whole belly wall, front and sides, as if about to be poked. The waist does not suck in and the ribs do not flare.

| Rule | Evidence | Source |
|---|---|---|
| **Brace before the rep starts** on every standing, hinged or plank exercise | Weak to Moderate | ACE: "Stiffen your core and abdominal muscles" [[1]][r1]; Grenier & McGill 2007 [[31]][r31] |
| **Brace, do not hollow.** Tightening everything steadies the spine more than drawing the navel in | Weak (small study plus a model; read only through summaries) | Grenier & McGill 2007 [[31]][r31] |
| **Keep breathing. Breathe out on the hard part**, in on the easy part | Convention, with one blood-pressure study behind it | ACE [[1]][r1] [[10]][r10]; Narloch & Brandstater 1995 [[33]][r33] |
| **Squeeze the glutes** in planks, bridges, push-ups and at the top of a hinge | Convention | ACE [[3]][r3] [[11]][r11] [[19]][r19] |
| **Shoulder blades down and back** for presses, rows and raises; no shrugging | Convention; one small model study for the bench | ACE [[10]][r10] [[14]][r14]; Noteboom et al. 2024 [[37]][r37] |

**Breath holding.** Holding the breath and straining (the Valsalva manoeuvre) raises pressure in the belly, which "may assist with spine stability" [[32]][r32]. It also raises blood pressure sharply: 311/284 against 198/175 mmHg at maximum effort in ten male athletes [[33]][r33]. The same review says the health risks "remain unconfirmed" [[32]][r32]. For a hobby app with unknown users, "keep breathing" is the safe default *(analysis)*. Anyone with high blood pressure or a heart condition should ask their doctor.

ACE's dead bug page says "Draw your belly button towards your spine" [[22]][r22]. That is hollowing. The app uses "ribs down, lower back stays on the floor" instead *(analysis, following [[31]][r31])*.

---

## 5. Head and neck

**Rule (Convention):** the head continues the line of the spine. Look at the floor a metre or two ahead in a plank, push-up, row or bird dog. Do not crane up to look forward. Sources: ACE push-up, row, bird dog, side plank [[11]][r11] [[14]][r14] [[21]][r21] [[20]][r20].

ACE's bodyweight squat says "tilt your head slightly up" [[1]][r1]. For standing work the app says "eyes forward" *(analysis)*.

---

## 6. Every exercise

One row per catalog exercise. "Neutral", "brace" and "hip-width" mean what §1, §2 and §4 define. A cell marked *(a)* is analysis: the source page was silent or missing.

### 6.1 Squat and hinge

| Exercise | Feet and legs | Back | Brace or squeeze | Upper body and head | Source |
|---|---|---|---|---|---|
| **Box squat** | Shoulder-width, toes slightly out, heels down. Knees over the second toe | Neutral. Hips go back first | Brace before sitting; stay tight on the box *(a)* | Dumbbell at the chest, elbows in. Eyes forward | [[1]][r1] [[2]][r2] |
| **Goblet squat** | As box squat. Depth: only as far as the back stays neutral and heels stay down *(a)* | Neutral; the tailbone does not tuck under at the bottom *(a)* | Brace | Dumbbell upright on the chest, "elbows close to the rib cage" | [[1]][r1] [[2]][r2] |
| **Wall sit** | Hip-width, feet far enough out that knees sit over ankles. Knees over the second toe | Tailbone, lower and middle back on the wall | Brace lightly; breathe | Hands off the thighs *(a)* | [[23]][r23] (ball version) |
| **Leg press** | "Toes pointing forward", heels flat on the plate; hip- to shoulder-width *(a)* | Back and tailbone stay on the pad; hips do not lift | Brace; breathe out on the press | "Do not hyperextend (lock-out) your knees" | [[24]][r24] |
| **Glute bridge** | Hip-width, feet flat, push through the heels | Ribs down. "Avoid pushing your hips too high": that arches the lower back | Belly gently tight, then lift by squeezing the glutes | Head and shoulders stay on the floor | [[3]][r3] |
| **Romanian deadlift** | Hip-width, "slight bend in the knees" that does not change | Neutral, chest lifted. Stop lowering when the back starts to round | Brace; squeeze the glutes to stand | Shoulder blades down. Weights slide close to the legs. Chin tucked | [[4]][r4] [[5]][r5] |
| **Squat jump** | Hip-width. Land softly on the mid-foot, then heels; hips back and down | Neutral, trunk slightly forward | Brace | Knees soft on landing, over the toes, not falling in *(a for "not falling in")* | [[25]][r25]; §3 |

### 6.2 Lunge and step

| Exercise | Feet and legs | Back | Brace or squeeze | Upper body and head | Source |
|---|---|---|---|---|---|
| **Reverse lunge** | Start hip-width; step straight back and keep that width. Front foot flat, front knee over the second toe | Neutral, "chest raised". Drop the hips down, not forward | Brace | Shoulders level, eyes forward | [[6]][r6] [[7]][r7] |
| **Bulgarian split squat** | Back foot on a bench about knee height. Front foot far enough forward that the heel stays down *(a)* | "Keep the back straight"; a slight forward lean is fine | Brace | Hips and shoulders square to the front *(a)* | [[8]][r8] |
| **Low step-up** | Whole foot on the step. Knee over the second toe; foot and ankle do not roll in or out | Upright; a slight forward lean is allowed | Brace; push with the top leg | Shoulders down, no shrug | [[9]][r9] |
| **Slow step-down** | As step-up, in reverse. Standing knee stays over the middle toes; hips stay level | Upright | Brace | Hands on hips make a tilting pelvis easy to see *(a)* | [[9]][r9]; *(a)* |
| **Single-leg balance** | Standing foot flat, knee soft and over the middle of the foot | Tall, neutral | Brace lightly; standing-side glute on | Hips level. A wall or chair within reach | *(a)*; no source page |

### 6.3 Push

| Exercise | Feet and legs | Back | Brace or squeeze | Upper body and head | Source |
|---|---|---|---|---|---|
| **DB bench press** | Feet flat on the floor | Head, shoulders and buttocks stay on the bench. No big arch | Shoulder blades down and back, pinned to the bench | Wrists straight, thumbs wrapped. Lower to mid-chest. Elbows below shoulder line, not straight out sideways *(a)* | [[10]][r10] [[37]][r37] |
| **Push-up** | Feet together or hip-width; legs straight | One straight line. No sagging lower back, no raised hips | Brace; "engage glutes and quads" | Hands about shoulder-width, under the shoulders. Head in line. Elbows closer to the sides "may" ease the shoulder | [[11]][r11] |
| **DB overhead press** | Hip-width, knees soft *(a; the source page is seated)* | Ribs down. The lower back does not arch as the arms go up | Brace; glutes on *(a)* | Shoulder blades down. Wrists straight, "elbows pointed slightly forward". Lower under control | [[12]][r12] |
| **Lateral raise** | Hip-width or slightly wider | Neutral; no leaning back | Brace | Elbows slightly bent. Raise to shoulder height, no higher. No shrug | [[13]][r13] |
| **Overhead triceps extension** | Split stance or hip-width | Ribs down; no arch | Brace | Upper arms vertical, elbows shoulder-width, not flaring. Lower to about 90° | [[17]][r17] |

### 6.4 Pull

| Exercise | Feet and legs | Back | Brace or squeeze | Upper body and head | Source |
|---|---|---|---|---|---|
| **DB row** | Knee under hip and hand under shoulder on the bench; other foot flat on the floor | "Your back should be flat and head aligned with your spine". No twisting to lift | Brace lightly | Shoulder blade down and back first. Upper arm close to the body | [[14]][r14] |
| **Ring row** | Heels down, legs straight *(a)* | One straight line, like a plank *(a)* | Brace; squeeze the glutes *(a)* | Shoulder blades together at the top. Head in line | *(a)*, from plank [[18]][r18] and row [[14]][r14] |
| **Band row** | Hip-width or split stance, knees soft *(a)* | Tall and neutral; no leaning back to pull *(a)* | Brace | Squeeze the shoulder blades together; elbows close to the ribs | *(a)*, from [[15]][r15] |
| **Cable row** | Feet planted on the plates, "knees bent" | "Maintain a straight back", "lift the chest". The torso does not swing | Brace *(a)* | "Pulling the elbows backwards close to the rib cage" | [[15]][r15] |
| **DB curl** | Hip-width, knees soft *(a)* | Tall; no leaning back | Brace *(a)* | Elbows stay at the sides. "Keep chest still, using just the arms" | [[16]][r16] |

### 6.5 Core, mobility, cardio

| Exercise | Feet and legs | Back | Brace or squeeze | Upper body and head | Source |
|---|---|---|---|---|---|
| **Plank** | Toes tucked, legs straight | Straight line. No sagging, no hips in the air | Brace; squeeze the glutes; "Continue to breath" | Elbows "directly under your shoulders". No shrug. Look at the floor | [[18]][r18] |
| **Side plank** | Feet stacked. Knees down is the easier version | "Straight line from head to heels"; hips do not drop or fold back | "Squeeze the muscles of the stomach and glutes" | Elbow "directly under" the shoulder. Head in line | [[19]][r19] [[20]][r20] |
| **Bird dog** | Knees under hips | Neutral and still. Lift the leg only as high as the back keeps its shape | Brace first, then reach | Hands under shoulders. Hips and shoulders level, no twist. Look at the floor | [[21]][r21] [[30]][r30] |
| **Dead bug** | Knees over hips at 90° | Lower back keeps its contact with the floor as the limbs lower | Ribs down; keep breathing | Arms over the shoulders. Head on the floor | [[22]][r22]; §4 |
| **Cat-cow** | Knees under hips | Rounds up, then sags gently: the one exercise where the back moves on purpose | None. Move with the breath | Hands under shoulders. No forcing the end of the range | *(a)*; no source page |
| **Hip flexor stretch** | Half-kneeling. Front knee over the ankle; back knee on something soft | Tall. Tuck the pelvis; do not lean back into an arch | Squeeze the back-leg glute | Hips square to the front | *(a)*; no source page |
| **Easy treadmill walk** | Natural stride | Tall | None | Arms swing. Rail for balance only | *(a)*; no source page |

---

## 7. Audit: every exercise, 2026-12-13

Each of the 29 exercises was checked three ways: its form points and cues against §6, its man and woman picture against its form points, and the numbered dots on both pictures. Pictures were viewed at 1000 px (man) and 600 px (woman).

**Verdicts:** ✓ shows the form · △ small fault, worth fixing at the next redo · ✗ shows a fault, redo · — no picture.

### 7.1 Squat and hinge

| Exercise | Picture | Finding |
|---|---|---|
| Box squat | ✓ | Back flat, shins upright, heels down. Woman: dot 1 (Back) sits in the air behind her |
| Goblet squat | ✗ | Bottom pose is very deep, upper body curled, pelvis tucked under. Its own form point says to stop above that depth |
| Wall sit | △ | Hands rest on the knees, which takes load off the thighs. Back on the wall, thighs level, knees over ankles: right |
| Leg press | △ | In the start pose the legs look fully straight. The form point says to stop short of straight |
| Glute bridge | — | |
| Romanian deadlift | — | The lift where a wrong back matters most has no picture |
| Squat jump | — | |

### 7.2 Lunge and step

| Exercise | Picture | Finding |
|---|---|---|
| Low step-up | ✓ | Whole foot on the step, knee over the foot, tall at the top |
| Slow step-down | ✗ | Man: the standing knee falls inward, the other foot stands flat on the floor carrying weight, and one foot hangs off the step at the start. Woman: a different, side-on pose, so all five dots land on the wrong body parts. *Since this audit (2026-12-13): the man's picture was redone as a side view, and each picture has its own dot positions* |
| Reverse lunge | ✓ | Upright, front shin vertical, back knee off the floor |
| Bulgarian split squat | — | |
| Single-leg balance | ✓ | Front view; hips level, knee over the foot |

### 7.3 Push

| Exercise | Picture | Finding |
|---|---|---|
| DB bench press | ✓ | Head, shoulders and hips on the bench, feet flat |
| Push-up | △ | Body line right. In the bottom pose the head is lifted to look forward |
| DB overhead press | — | |
| Lateral raise | — | |
| Overhead triceps extension | — | |

### 7.4 Pull

| Exercise | Picture | Finding |
|---|---|---|
| DB row | ✗ | End pose: upper back humped, shoulder hiked. Head craned up in both poses. Woman: dots 1 and 5 sit in the air above her back |
| Ring row | ✓ | Straight line in both poses |
| Band row | ✓ | Tall, band at chest height. Woman: dots 1 and 4 sit just off her body |
| Cable row | ✓ | Tall in both poses, knees slightly bent |
| DB curl | — | |

### 7.5 Core, mobility, cardio

| Exercise | Picture | Finding |
|---|---|---|
| Plank | △ | Line right. The head is lifted to look forward; the form point says to look at the floor |
| Side plank | ✓ | Straight line, elbow under the shoulder |
| Bird dog | ✓ | Leg at hip height, back flat. Gaze slightly forward |
| Dead bug | △ | Back flat on the mat. The head is lifted off the mat in the end pose; the form point says it rests |
| Cat-cow | ✓ | |
| Hip flexor stretch | △ | The end pose pushes the chest forward with a hollow lower back. It does not show the tailbone tuck that makes the stretch work ([exercise-sensations.md §3.5](exercise-sensations.md#35-core-mobility-cardio)). Start and end look almost the same |
| Easy treadmill walk | ✓ | Woman: dots 2 and 3 sit off her body |

### 7.6 Totals

| | Count | Which |
|---|---|---|
| ✓ Shows the form | 12 | box squat, step-up, reverse lunge, single-leg balance, bench press, ring row, band row, cable row, side plank, bird dog, cat-cow, walk |
| △ Small fault | 6 | wall sit, leg press, push-up, plank, dead bug, hip flexor stretch |
| ✗ Redo | 3 | goblet squat, DB row, slow step-down |
| — No picture | 8 | glute bridge, Romanian deadlift, Bulgarian split squat, squat jump, overhead press, lateral raise, curl, triceps extension |

The woman pictures copy the man's poses (ADR-032) and share every fault above, except the step-down, where her pose differs.

**What no picture shows.** 19 of the 21 pictures are side views. Leg width, toe angle, knee direction and elbow angle cannot be seen in them. What to brace cannot be seen in any picture.

**Dots on the woman pictures.** The dots have one position per form point, placed on the man. On five woman pictures a dot misses her body: box squat, DB row, band row, walk, and the whole step-down. Either each point gets a second position, or the woman pictures are redone to the man's outline.

**Next step** (backlog F30): the pictures to redo and to make are listed with their prompts in [`assets/exercises/FORM-PICTURES.md`](../../assets/exercises/FORM-PICTURES.md). Every new picture is checked against its row in §6 and its form points, not by a general look.

---

## 8. Audit: form points and cues

All 29 sets of form points and cues in `data/exercises.json` were compared with §6 on 2026-12-13. **They agree on the back, leg width, knees and bracing.** Five wordings claimed more than the sources support. All five were changed the same day:

| Exercise | Was | Why | Now |
|---|---|---|---|
| Box squat, goblet squat | "Toes turned out a little (15–30°)" | ACE gives no number [[1]][r1]. The one study warns against a large angle with a narrow stance [[27]][r27] | "Toes turned out a little" |
| DB bench press, push-up | Elbows "about 45–60°" / "about 45°" | ACE gives no angle [[10]][r10] [[11]][r11]. In a model, 45° raised one shoulder force against 70° [[37]][r37] | "Below shoulder height: an arrow shape, not a T" |
| Plank | "Pull your belly in" | Bracing steadies more than drawing in (§4) [[31]][r31]. The tailbone tuck stays: it raises belly activity ([exercise-sensations.md §3.5](exercise-sensations.md#35-core-mobility-cardio)) | "Brace your belly and tuck your tailbone slightly" |
| Squat jump | Land "balls of the feet, then heels"; cue "toes then heels" | ACE: "mid-foot", then heels [[25]][r25] | "Mid-foot, then heels", in the form point and the cue |
| Wall sit | Avoid "knees … going past the toes" | Right for a wall sit. Not a general rule (§3) | Kept; not to be copied to squats |

**Left as they are, with a caution:** the app tells the user to squeeze the shoulder blades in rows. That did not raise mid-back activity in one study, but it is harmless and keeps the shoulders down.

---

## Not read

- **Myer, Kushner, Brent et al. 2014**, "The back squat: a proposed assessment of functional deficits…", *Strength Cond J* 36(6):4–27. The page was blocked and the PDF had no readable text. It holds a ten-point squat checklist and would be the best single source for §6.1. https://pubmed.ncbi.nlm.nih.gov/25506270/
- **Schoenfeld 2010**, "Squatting kinematics and kinetics and their application to exercise performance", *J Strength Cond Res* 24(12):3497–3506. Only the abstract was seen; it gives no stance or spine detail. https://pubmed.ncbi.nlm.nih.gov/20182386/
- No study was found for: overhead press and lower-back arch (only a seated posture study [[39]][r39]), leg press and the pelvis lifting, push-up elbow angle. Those rows rest on ACE pages.
- Green & Comfort 2007 [[38]][r38] (bench grip width) is expert opinion, as a later paper notes [[37]][r37]. It is not used for a rule here.

---

## Sources

ACE exercise library pages (opened 2026-12-13):

1. Bodyweight squat [[1]][r1] · 2. Goblet squat [[2]][r2] · 3. Glute bridge [[3]][r3] · 4. Romanian deadlift [[4]][r4] · 5. ACE Technique Series: Romanian Deadlift, 2016 [[5]][r5] · 6. Forward lunge [[6]][r6] · 7. Reverse lunge [[7]][r7] · 8. Bulgarian split squat [[8]][r8] · 9. Step-up [[9]][r9] · 10. Chest press [[10]][r10] · 11. Push-up [[11]][r11] · 12. Seated overhead press [[12]][r12] · 13. Lateral raise [[13]][r13] · 14. Single-arm row [[14]][r14] · 15. Seated row [[15]][r15] · 16. Biceps curl [[16]][r16] · 17. Triceps extension [[17]][r17] · 18. Front plank [[18]][r18] · 19. Side plank [[19]][r19] · 20. Side plank, modified [[20]][r20] · 21. Bird dog [[21]][r21] · 22. Supine dead bug [[22]][r22] · 23. Stability ball wall squats [[23]][r23] · 24. Seated leg press [[24]][r24] · 25. Squat jumps [[25]][r25]

Papers:

- [[26]][r26] Fry AC, Smith JC, Schilling BK. Effect of knee position on hip and knee torques during the barbell squat. *J Strength Cond Res* 2003;17(4):629–633. Abstract.
- [[27]][r27] Lorenzetti S et al. How to squat? Effects of various stance widths, foot placement angles and level of experience on knee, hip and trunk motion and loading. *BMC Sports Sci Med Rehabil* 2018;10:14. Abstract.
- [[28]][r28] Saraceni N et al. To flex or not to flex? Is there a relationship between lumbar spine flexion during lifting and low back pain? *J Orthop Sports Phys Ther* 2020;50(3):121–130. Abstract, through summaries and the [university's release](https://www.curtin.edu.au/news/media-release/curtin-study-prompts-re-think-of-lifting-with-a-straight-back/).
- [[29]][r29] Callaghan JP, McGill SM. Intervertebral disc herniation: studies on a porcine model exposed to highly repetitive flexion/extension motion with compressive force. *Clin Biomech* 2001;16(1):28–37. Abstract.
- [[30]][r30] McGill S. Core training: evidence translating to better performance and injury prevention. *Strength Cond J* 2010;32(3):33–46. Full text; end page not checked.
- [[31]][r31] Grenier SG, McGill SM. Quantification of lumbar stability by using 2 different abdominal activation strategies. *Arch Phys Med Rehabil* 2007;88:54–62. Secondary summaries only.
- [[32]][r32] Hackett DA, Chow CM. The Valsalva maneuver: its effect on intra-abdominal pressure and safety issues during resistance exercise. *J Strength Cond Res* 2013;27(8):2338–2345. Abstract.
- [[33]][r33] Narloch JA, Brandstater ME. Influence of breathing technique on arterial blood pressure during heavy weight lifting. *Arch Phys Med Rehabil* 1995;76(5):457–462. Abstract.
- [[34]][r34] Webster KE, Hewett TE. Meta-analysis of meta-analyses of anterior cruciate ligament injury reduction training programs. *J Orthop Res* 2018;36(10):2696–2708. Abstract.
- [[35]][r35] Romero-Franco N et al. *Orthop J Sports Med* 2020;8(12). Systematic review of landing measures and knee injury. Abstract.
- [[36]][r36] Hewett TE et al. Biomechanical measures of neuromuscular control and valgus loading of the knee predict anterior cruciate ligament injury risk in female athletes. *Am J Sports Med* 2005;33(4):492–501. Abstract.
- [[37]][r37] Noteboom L et al. Effects of bench press technique variations on musculoskeletal shoulder loads and potential injury risk. *Front Physiol* 2024;15:1393235. Ten lifters, 16 kg bar, model estimates.
- [[38]][r38] Green CM, Comfort P. The affect of grip width on bench press performance and risk of injury. *Strength Cond J* 2007;29(5):10–14. Catalogue record.
- [[39]][r39] McKean M, Burkett BJ. Overhead shoulder press – In-front of the head or behind the head? *J Sport Health Sci* 2015;4(3):250–257. Repository record.

[r1]: https://www.acefitness.org/resources/everyone/exercise-library/135/bodyweight-squat/
[r2]: https://www.acefitness.org/resources/everyone/exercise-library/362/goblet-squat/
[r3]: https://www.acefitness.org/resources/everyone/exercise-library/49/glute-bridge/
[r4]: https://www.acefitness.org/resources/everyone/exercise-library/317/romanian-deadlift/
[r5]: https://www.acefitness.org/continuing-education/prosource/january-2016/5767/ace-technique-series-romanian-deadlift/
[r6]: https://www.acefitness.org/resources/everyone/exercise-library/94/forward-lunge/
[r7]: https://www.acefitness.org/resources/everyone/exercise-library/319/reverse-lunge/
[r8]: https://www.acefitness.org/resources/everyone/exercise-library/366/bulgarian-split-squat/
[r9]: https://www.acefitness.org/resources/everyone/exercise-library/28/step-up/
[r10]: https://www.acefitness.org/resources/everyone/exercise-library/19/chest-press/
[r11]: https://www.acefitness.org/resources/everyone/exercise-library/41/push-up/
[r12]: https://www.acefitness.org/resources/everyone/exercise-library/45/seated-overhead-press/
[r13]: https://www.acefitness.org/resources/everyone/exercise-library/26/lateral-raise/
[r14]: https://www.acefitness.org/resources/everyone/exercise-library/126/single-arm-row/
[r15]: https://www.acefitness.org/resources/everyone/exercise-library/48/seated-row/
[r16]: https://www.acefitness.org/resources/everyone/exercise-library/70/bicep-curl/
[r17]: https://www.acefitness.org/resources/everyone/exercise-library/74/triceps-extension/
[r18]: https://www.acefitness.org/resources/everyone/exercise-library/32/front-plank/
[r19]: https://www.acefitness.org/resources/everyone/exercise-library/303/side-plank/
[r20]: https://www.acefitness.org/resources/everyone/exercise-library/99/side-plank-modified/
[r21]: https://www.acefitness.org/resources/everyone/exercise-library/14/bird-dog/
[r22]: https://www.acefitness.org/resources/everyone/exercise-library/147/supine-dead-bug/
[r23]: https://www.acefitness.org/resources/everyone/exercise-library/69/stability-ball-wall-squats/
[r24]: https://www.acefitness.org/resources/everyone/exercise-library/154/seated-leg-press/
[r25]: https://www.acefitness.org/resources/everyone/exercise-library/116/squat-jumps/
[r26]: https://pubmed.ncbi.nlm.nih.gov/14636100/
[r27]: https://doi.org/10.1186/s13102-018-0103-7
[r28]: https://doi.org/10.2519/jospt.2020.9218
[r29]: https://pubmed.ncbi.nlm.nih.gov/11114441/
[r30]: https://doi.org/10.1519/SSC.0b013e3181df4521
[r31]: https://brookbushinstitute.com/article/abdominal-bracing-provides-greater-lumbar-stability-than-hollowing
[r32]: https://pubmed.ncbi.nlm.nih.gov/23222073/
[r33]: https://pubmed.ncbi.nlm.nih.gov/7741618/
[r34]: https://pubmed.ncbi.nlm.nih.gov/29737024/
[r35]: https://doi.org/10.1177/2325967120966952
[r36]: https://core.ac.uk/download/301545198.pdf
[r37]: https://www.frontiersin.org/journals/physiology/articles/10.3389/fphys.2024.1393235/full
[r38]: https://salford-repository.worktribe.com/output/1804489/the-affect-of-grip-width-on-bench-press-performance-and-risk-of-injury
[r39]: https://research.usc.edu.au/esploro/outputs/journalArticle/Overhead-shoulder-press--In-front-of/99448807302621

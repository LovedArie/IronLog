"""Writes data/ladders/<joint>.json: what each stage of a joint allows (F25, ADR-026).

Run from the repo root:  python tools/make_ladders.py
Edit the texts here, run it, commit the JSON. The app reads only the JSON.
"""
import json
import os

UNLOCK = ("A step up is offered after 2 weeks with all planned sessions, "
          "no pain above 3 and a weekly rating of 2 or less.")

LADDERS = {
    "Knee": ("knee", [
        "Low knee stress: box squat, glute bridge, wall sit, low step-up. Kneeling moves get a pad.",
        "+ medium: reverse lunge, goblet squat, leg press, higher step-up, single-leg RDL.",
        "+ high: Bulgarian split squat, deeper squats.",
        "Everything, incl. forward lunges; jumps only after a readiness gate.",
    ]),
    "Shoulder": ("shoulder", [
        "Low shoulder stress: rows, band work, planks. No pressing overhead.",
        "+ medium: push-ups and bench press, in a range that feels fine.",
        "+ high: overhead pressing, overhead triceps work.",
        "Everything, incl. fast overhead moves.",
    ]),
    "Lower back": ("lower-back", [
        "Low back stress: bridges, dead bug, bird dog, supported rows.",
        "+ medium: Romanian deadlift with light dumbbells, goblet squat.",
        "+ high: heavier hinges and loaded carries.",
        "Everything, incl. jumps (after a readiness gate).",
    ]),
    "Ankle": ("ankle", [
        "Low ankle stress: step-ups, balance holds, easy walking.",
        "+ medium: lunges, faster walking, side shuffles.",
        "+ high: split squats, quick direction changes.",
        "Everything, incl. jumps and running (after a readiness gate).",
    ]),
    "Hip": ("hip", [
        "Low hip stress: bridges, gentle hip stretches, easy walking.",
        "+ medium: lunges and hinges in a comfortable range.",
        "+ high: split squats, deeper positions.",
        "Everything, incl. jumps (after a readiness gate).",
    ]),
    "Wrist": ("wrist", [
        "Low wrist stress: rows, dumbbell work with a straight wrist.",
        "+ medium: push-ups (fists or handles help), planks on the hands.",
        "+ high: heavier pressing with the wrist bent back.",
        "Everything.",
    ]),
    "Neck": ("neck", [
        "Low neck stress only: supported positions, no straining.",
        "+ medium: most moves with a relaxed neck.",
        "+ high: heavier loads carried on the shoulders.",
        "Everything.",
    ]),
}

os.makedirs("data/ladders", exist_ok=True)
for joint, (stem, texts) in LADDERS.items():
    doc = {"version": 1, "joint": joint, "stages": [
        {"stage": i + 1, "text": text, "unlocks": UNLOCK if i < 3 else ""}
        for i, text in enumerate(texts)]}
    with open(f"data/ladders/{stem}.json", "w", encoding="utf-8", newline="\n") as f:
        json.dump(doc, f, indent=2, ensure_ascii=False)
        f.write("\n")
print("wrote", len(LADDERS), "ladders")

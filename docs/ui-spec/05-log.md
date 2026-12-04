# 05 Log

> **What this is**: everything that happened, day by day, editable. **Read
> it when** you build `LogPage.qml` or the edit/undo sheets. Back to the
> [UI spec index](README.md).

---

## LG-1 Log

<img src="img/log.png" width="240" alt="Log: day strip, Sun 22 selected, Strength B and Badminton entries, Add to Sun button">

| | |
|---|---|
| **Job** | See and fix what was logged |
| **Opens from** | Log tab |
| **Backlog · UC** | F3, F11 · UC-02, UC-08, UC-13 |
| **Prototype** | ✅ |

**Layout**: header "Log"; **day strip** (horizontal, scrolls, today at the
right end, selected day filled); the day's heading ("SUN 22"); one row per
entry: title (Strength B, Badminton, Morning stretch…) + meta ("42 min · 8
sets", "60 min · hard") + ›; **+ ADD TO SUN** (primary).

**States**

| State | Shows |
|---|---|
| Empty day | "Nothing logged on Mon 23." + the Add button |
| Rest day with a pause | "Paused · Exams" line |

**Wide windows**: from 840 dp, the entry opens in a pane on the right instead of the sheet ([DW-3](11-desktop-and-wide-windows.md#dw-3-the-four-tabs-expanded-and-large)).

---

## LG-2 Entry sheet

<img src="img/sheet-log-entry.png" width="220" alt="Entry sheet: Strength B, each set with Edit and Delete, Done">

**Layout**: entry title + "Sun 22 · 42 min · 8 sets"; one row per set
("DB row 25 lb × 10") with **Edit** and **Delete**; **DONE**.

**Actions**: Edit → set editor (steppers for weight, reps, RIR, type,
note); Delete → removed at once, snackbar **Undo** (G12, F3).

---

## LG-3 Add sheet and form

<img src="img/sheet-log-add.png" width="220" alt="Add to Sun 22: Strength, Cardio, Badminton, Stretch, Body check-in">

**Layout**: "Add to Sun 22"; choices: Strength · Cardio · Badminton ·
Stretch · Body check-in.

| Choice | Goes to |
|---|---|
| Strength | Train now (a session logs its sets) |
| Cardio | Form: minutes stepper (±5) · later (F27): speed, incline, "how did it feel" |
| Badminton | Form: minutes + intensity chips easy / medium / hard |
| Stretch | Form: minutes |
| Body check-in | Check-in sheet ([PR-3](06-progress.md#pr-3-weekly-check-in-sheet)) |

**Rules**: back-dated entries count for the streak of that week (F14).

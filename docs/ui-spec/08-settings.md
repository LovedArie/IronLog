# 08 Settings

> **What this is**: the settings list and the equipment editor. **Read it
> when** you build `SettingsPage.qml`. Back to the [UI spec index](README.md).

---

## SE-1 Settings

<img src="img/settings.png" width="240" alt="Settings: profile, places and equipment, training, game, look, privacy and data, about">

| | |
|---|---|
| **Job** | Change anything set during onboarding, plus app behaviour |
| **Opens from** | You → ⚙ |
| **Backlog · UC** | F5, F4, F21 · UC-14, UC-23 |
| **Prototype** | ✅ |

All rows are `SettingsRow` (label · value · chevron / switch / segmented),
grouped in cards:

| Group | Rows |
|---|---|
| **Profile** | Goal program · Training days · **Body limitations** (→ YU-7) · **Sport** (name · days → [CP-6](10-coach-plus.md#cp-6-sport-profile)) |
| **Places & equipment** | Home · Gym · Limited (cramming checklist) → SE-2 |
| **Training** | Units kg / lb · Default rest (90 s) · Keep screen on in session · Sounds · Vibration |
| **Game** | Play it like a game (switch) · Game rules v2 — how it works |
| **Look** | Theme System / Light / Dark · Reduce motion · **Exercise pictures** Man / Woman (every how-to picture and clip; ADR-032; see [ST-1](04-stretch.md#st-1-stretch-player)) |
| **Privacy & data** | Account & sync (short status → [AC-3](09-onboarding-and-account.md#ac-3-account-and-sync)) · Photo lock & key backup · Backups & CSV export ("7 on this phone" → [AC-5](09-onboarding-and-account.md#ac-5-backups-and-csv-export)) |
| **About** | Not medical advice · credits |
| *Prototype only* | Replay first run (→ [ON-1](09-onboarding-and-account.md#first-run-on-1--on-10)) · **Network** Online / Offline / Down (shows the AC-3 states). Not in the app |

**Rules**: sounds and vibration are separate (G17); theme default System;
turning the game off keeps everything (ADR-021).

**Wide windows**: Settings opens beside the rail in one centred column; *Keep screen on* and *Vibration* show only where the device can do them ([DW-4, DW-8](11-desktop-and-wide-windows.md#dw-4-pages-and-task-flows)).

---

## SE-2 Equipment per place

<img src="img/settings-equipment.png" width="220" alt="Home equipment: dumbbell weights chips, other equipment chips, space options">

**Layout**: ‹ · "Home equipment"; **Dumbbells (lb)**: chips 5–50 (filled =
owned); **Other (tap to toggle)**: Bands, Mat, Treadmill, Bench, Pull-up
bar, Box, Kettlebell, Barbell, Cables, Machines; **Space**: Small space ·
Quiet only; caption "Used by Train now when you pick home. Weights are your
real dumbbells, so suggested loads always exist."

**Rules**: the planner suggests only weights that exist here (P4, P11).

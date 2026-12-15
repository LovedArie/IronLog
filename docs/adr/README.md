# Architecture Decision Records (ADRs)

One file per architecture decision: the context, what was decided, what it
costs, and what else was considered. `docs/arc42.md` §9 holds the summary
table; the **reasoning lives here**.

> **Why separate files?** A decision is a moment in time. Keeping each one
> in its own file means its history (`git log docs/adr/ADR-015-*.md`) is the
> history of that decision alone, and arc42 stays readable.

## Rules

1. **Never rewrite an accepted ADR's decision.** If it changes, write a new
   ADR that *supersedes* it, and set the old one's status to
   `Superseded by ADR-0NN`. Typos and links can be fixed freely.
2. **Numbers are permanent** and never reused (same rule as the backlog ids).
3. **Proposed → Accepted** when the evidence arrives (e.g. ADR-012 after the
   QML spike, I4). Write *why* in the Consequences section.
4. New ADR: copy [template.md](template.md) to `ADR-0NN-short-slug.md`, add
   a row below and in arc42 §9, in the same commit as the change it records.

## Status values

`Proposed` · `Accepted` · `Rejected` · `Deprecated` · `Superseded by ADR-0NN`

## Index

| # | Decision | Status | Date |
|---|---|---|---|
| [001](ADR-001-three-layers.md) | Three layers as three CMake targets | Accepted | 2026-11-23 |
| [002](ADR-002-own-date-type.md) | Own `Date` type in core instead of `QDate` | Accepted | 2026-11-23 |
| [003](ADR-003-setentry-invariant.md) | `SetEntry` invariant via private constructor + `std::optional` factory | Accepted | 2026-11-23 |
| [004](ADR-004-stats-free-functions.md) | Analysis as free functions (`stats::`) | Accepted | 2026-11-23 |
| [005](ADR-005-jsonstore-pure-fabrication.md) | Persistence as a Pure Fabrication (`JsonStore`) | Accepted | 2026-11-23 |
| [006](ADR-006-single-controller.md) | All writes through one `TrainingController` + signals | Accepted | 2026-11-23 |
| [007](ADR-007-atomic-save.md) | Atomic saves; never overwrite an unreadable file | Accepted | 2026-11-23 |
| [008](ADR-008-hand-painted-chart.md) | Hand-painted chart (no QtCharts) | Accepted | 2026-11-23 |
| [009](ADR-009-app-name-only.md) | Set only the application name (no organization name) | Accepted | 2026-11-23 |
| [010](ADR-010-schema-v2-one-migration.md) | Schema v2 in one migration | Accepted | 2026-11-23 |
| [011](ADR-011-phone-first.md) | Phone-first: Android, web (WASM) and Windows | Accepted | 2026-11-23 |
| [012](ADR-012-qml-ui.md) | Qt Quick (QML) for the new UI | Proposed | 2026-11-23 |
| [013](ADR-013-rule-based-planner.md) | Rule-based planner; AI later on top | Accepted | 2026-11-23 |
| [014](ADR-014-derived-game-state.md) | Game state derived from the log | Accepted | 2026-11-23 |
| [015](ADR-015-record-level-merge.md) | Record-level merge on top of TickTimer's revisioned protocol | Accepted | 2026-11-23 |
| [016](ADR-016-qhttpserver-behind-caddy.md) | QHttpServer behind Caddy on loopback | Superseded by 033 | 2026-11-23 |
| [017](ADR-017-systemd-no-docker.md) | systemd, no Docker, on the existing VPS | Accepted | 2026-11-23 |
| [018](ADR-018-risk-driven-order.md) | Risk-driven milestone order | Accepted | 2026-11-23 |
| [019](ADR-019-personal-docs-out-of-repo.md) | Personal training documents stay out of the public repo | Accepted | 2026-11-23 |
| [020](ADR-020-photo-envelope-encryption.md) | Progress photos: envelope encryption | Accepted | 2026-11-23 |
| [021](ADR-021-optional-game.md) | Game layer is optional per user | Accepted | 2026-11-23 |
| [022](ADR-022-game-rules-v2.md) | Game rules v2 (evidence-based) | Accepted | 2026-11-23 |
| [023](ADR-023-four-tab-navigation.md) | Four-tab navigation (Today · Log · Progress · You) | Accepted | 2026-11-23 |
| [024](ADR-024-exercise-pictures-drawn-by-code.md) | Exercise pictures drawn by code (form animation + muscle map) | Rejected | 2026-11-23 |
| [025](ADR-025-exercise-pictures-from-chatgpt.md) | Exercise pictures generated with ChatGPT (anime character + muscle diagram) | Accepted | 2026-11-23 |
| [026](ADR-026-body-limitations.md) | Body limitations replace the knee-only stage | Accepted | 2026-12-02 |
| [027](ADR-027-gates-and-triggers.md) | One engine for gates, goal tests and triggers | Accepted | 2026-12-02 |
| [028](ADR-028-daily-stretch.md) | Daily stretch — static in the morning, moving before play | Accepted | 2026-12-02 |
| [029](ADR-029-cardio-program.md) | Cardio program from a talk-test baseline | Accepted | 2026-12-02 |
| [030](ADR-030-sport-profile-and-prehab.md) | Sport profiles and prehab blocks as data | Accepted | 2026-12-02 |
| [031](ADR-031-exercise-choice-filter-then-score.md) | Exercise choice — safety filters first, then a score | Accepted | 2026-12-02 |
| [032](ADR-032-pictures-man-or-woman.md) | Exercise and stretch pictures in a man and a woman version | Proposed | 2026-12-02 |
| [033](ADR-033-own-small-http-server.md) | A small own HTTP server on QTcpServer, not QHttpServer | Accepted | 2026-12-03 |
| [034](ADR-034-login-key-and-plain-log.md) | Login key from PBKDF2; the log is not encrypted on the server | Accepted | 2026-12-03 |
| [035](ADR-035-phones-without-stores.md) | Phones without app stores — signed APK and a web app | Accepted | 2026-12-03 |
| [036](ADR-036-adaptive-layout-by-window-size.md) | One UI that adapts by window size; desktop is a first-class target | Proposed | 2026-12-04 |
| [037](ADR-037-form-check-on-pictures.md) | A form check per exercise — numbered points on the picture, plus form pictures | Proposed | 2026-12-13 |
| [038](ADR-038-one-exercise-and-no-repeats-in-a-day.md) | "Just one exercise", and no exercise planned twice in a day | Accepted | 2026-12-13 |
| [039](ADR-039-logarithmic-level-curve.md) | A logarithmic level curve — each level costs 20 % more | Accepted | 2026-12-14 |

# tests/

Unit and integration tests, using **Catch2 v2** (single header:
`include/catch.hpp`). CTest runs them.

```bash
ctest --test-dir build --output-on-failure
```

## Files

CMake picks up every `.cpp` in the two folders — a new test file needs no
CMake edit (re-run CMake once so it sees the file).

| Files | Build into | Test | Need Qt? |
|---|---|---|---|
| `test_main.cpp` | `catch_main` (OBJECT library) | — Catch2's `main()`, compiled once and shared | No |
| `core/test_*.cpp` | `test_core` | The rules: dates, stats and PRs, body limitations and pain, planner, session review, stretching, prehab, cardio program, gates and triggers, game (XP, decay, pauses, quest, streak), CSV, sync merge | No |
| `services/test_*.cpp` | `test_services` | Saving and loading (v2 round-trip, v1 migration, broken files, backups), the training content in `data/` loads, zip export | Qt Core only |

## Conventions

- One `TEST_CASE` per rule, named `"Area: the rule in plain words"`.
- Use `REQUIRE` when later lines depend on it (stops the test), `CHECK`
  otherwise (keeps going and reports every failure).
- Never read the real clock in a test — pass dates in.
- File tests use `QTemporaryDir`, which deletes itself.

## Why Catch2 and not QtTest?

The core has no Qt, so its tests shouldn't either. Using one framework for
both test programs keeps things simple. (Earlier projects used QtTest for
GUI-level tests; for the QML screens we use headless screenshots instead: see README → Developer options.)

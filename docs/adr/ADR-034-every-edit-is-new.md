# ADR-034: Sync never adopts — every edit, undo included, is a new edit

- **Status:** Accepted
- **Date:** 2026-12-03
- **Deciders:** owner

## Context

ADR-015 merges two copies record by record: the newer `updatedAt` wins, a
tombstone beats an older edit. Building the sync client showed three ways
that rule can still lose data:

1. **Pull = replace.** TickTimer's client *adopted* the server's copy when
   the server had moved and the device had no edits. A new, empty server
   looks exactly like that, and the device was emptied (TickTimer ROLLOUT
   §2f).
2. **Undo by snapshot.** The QML app's undo put the old copy of the whole
   log back. With sync that (a) deletes records another device added since,
   and (b) can't delete anything: an undone set is simply *missing*, and the
   next merge brings it back from the server.
3. **Records without a fresh stamp.** About 50 view-model edits each had to
   remember to set `updatedAt` and to tombstone instead of erase. One
   forgotten stamp = an edit that never wins on the other device.

## Decision

- **The server's copy is always merged in, never adopted.** One sync =
  `GET` → `sync::merge(local, remote)` → `PUT` if the server lacks
  anything (`fromLocal > 0`) or the device has edits; `409` → again, at
  most 3 times. The last revision is kept per **server + user**.
- **Every local change is stamped in one place.** `Controller` runs
  `sync::stampChanges(before, after, now)` on every edit: a changed record
  gets a stamp newer than its old one (even with a slow clock), an erased
  record comes back as a tombstone.
- **Undo, redo and "restore a backup" are new edits.** `sync::revert`
  changes only the records the undone change touched, then they are
  stamped. Records that arrived by sync since stay as they are.
- **A device's log belongs to its first account.** Signing in as anyone
  else on that device is refused, so one person's log can't be merged into
  another's account. Sample data is dropped at the first sign-in and never
  uploaded.
- **A copy this app can't fully read is never written over** (a newer
  schema, or records it had to skip): sync stops with "Update this app".

## Consequences

- A new or reset server can't empty a device; it gets everything uploaded
  (`test_online`: "moving to a new empty server uploads everything").
- Undo works across devices (`test_online`: "a delete and an undo reach the
  other device").
- Tombstones are kept forever. A year of deletes is small; pruning would
  need every device to have seen them (not needed yet).
- The undo stack survives a sync. Undoing then may overwrite a newer edit
  of the *same* record from the other device — you pressed Undo, so that
  is the intent.
- Switching accounts on one device needs its data reset. Rare for two
  people; written down in ROLLOUT.
- Sync is a little chattier: a GET before every PUT. `?have=N` keeps the
  GET tiny when nothing changed and nothing is waiting.

## Alternatives considered

- PUT first, GET only on 409 (arc42 R3 as first written) — saves one
  request, but needs a second code path and still has to merge on first
  contact with a server.
- Clear the undo stack after every sync — undo would vanish every few
  seconds while signed in.
- CRDTs — still more machinery than an append-mostly log needs (ADR-015).

## Sources

- TickTimer ROLLOUT §2f (the empty-server pull), design-addendum-sync.md
- `src/core/Sync.cpp`, `src/services/SyncService.cpp`,
  `tests/core/test_sync.cpp`, `tests/online/test_online.cpp`

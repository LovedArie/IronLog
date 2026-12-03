# ADR-033: Login key from PBKDF2 now; the KDF is stored per account

- **Status:** Accepted
- **Date:** 2026-12-03
- **Deciders:** owner
- **Amends:** [ADR-020](ADR-020-photo-envelope-encryption.md) — only *which* slow function makes the master key, until photos sync (F21)

## Context

ADR-020 and arc42 §8.8 promise that **the password never reaches the
server**: the app derives a *login key* and sends only that. ADR-020 names
Argon2id (libsodium) as the slow function. But sync (F15, F16) is needed
now, and photos (F21, the reason for libsodium) are not built yet.

Bringing libsodium in today means building it for Android (NDK) and Windows
(MinGW) before anything has run on a phone. TickTimer's first Android run
cost an evening on one missing native library (OpenSSL). Qt already has
PBKDF2 (`QPasswordDigestor`), on every platform IronLog targets.

## Decision

Make the login key with what Qt has, and store the recipe per account so it
can change later without a flag day:

```
master   = PBKDF2-HMAC-SHA256(NFKC(password), salt, 600 000)
loginKey = HMAC-SHA256(master, "ironlog login key v1")
```

The server keeps `salt`, `kdf` ("pbkdf2-sha256") and `iterations` per
account and returns them from `GET /prelogin`. It stores only
`SHA-256(keySalt + loginKey)`. When F21 brings libsodium, new accounts and
password changes use `kdf: "argon2id"`; old accounts move on their next
password change.

## Consequences

- The password still never leaves the device; a leaked `accounts.json`
  holds no password and no login key.
- No native crypto library on the phone yet. One less thing to package.
- PBKDF2 is weaker than Argon2id against GPU guessing (no memory cost).
  600 000 iterations is OWASP's figure; the 15-character minimum (NIST)
  does most of the work.
- ~1.4 s on a desktop (measured, Qt 6.4), a few seconds on a phone. It runs
  on a worker thread; device tokens mean it happens only when signing in.
- Two derived children (login key now, lock key with F21) from one master
  key: the HMAC label plays the part `crypto_kdf` plays in ADR-020.
- An app that doesn't know an account's `kdf` refuses to sign in rather
  than guess (tested: `Login key: an unknown KDF gives no key`).

## Alternatives considered

- libsodium Argon2id now — the right end state, but a native dependency on
  Android before the first phone run.
- Send the password over TLS and hash it on the server (TickTimer) — breaks
  ADR-020: the server must never be able to see it.
- A fast hash on the device — a leaked `accounts.json` would make guessing
  cheap.

## Sources

- OWASP Password Storage Cheat Sheet (PBKDF2-HMAC-SHA256: 600 000):
  https://cheatsheetseries.owasp.org/cheatsheets/Password_Storage_Cheat_Sheet.html
- NIST SP 800-63B-4 §3.1.1.2 (15 characters for password-only login;
  normalise Unicode before hashing) — arc42 §8.8
- Key vector checked against Python `hashlib` in `tests/services/test_loginkey.cpp`
- TickTimer ROLLOUT Stage 3 ("Qt for Android ships the TLS backend plugin and not OpenSSL")

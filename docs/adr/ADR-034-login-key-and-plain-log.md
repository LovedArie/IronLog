# ADR-034: Login key from PBKDF2; the log is not encrypted on the server

- **Status:** Accepted
- **Date:** 2026-12-03
- **Deciders:** owner

## Context

arc42 §8.8 says the password never reaches the server: the device sends a
key made from it. §8.14 planned Argon2id from libsodium for that, and left
one question open for F16: is the training log encrypted on the server too?

libsodium is not in any of the three kits (Windows, Android, WebAssembly).
Building it three times was more than sync needed to start.

## Decision

1. **Login key**: `master = PBKDF2-HMAC-SHA256(password, salt, 300 000)`,
   `login key = HMAC-SHA256(master, "ironlog login key v1")`
   (`services/LoginKey.h`, Qt Core only, checked against published test
   vectors). The salt and the count come from `GET /prelogin`, which also
   names the method (`"kdf": "pbkdf2-sha256"`), so Argon2id can replace it
   later without breaking old accounts.
2. **The server stores** a second PBKDF2 of the login key with its own
   salt, never the key itself. Device tokens are stored as SHA-256 hashes.
3. **The log is not encrypted** on the server. It is plain JSON in
   `/var/lib/ironlog/logs/<user>.json`, readable by the server admin.
4. **Forgot password**: the admin runs `ironlog-server --data DIR passwd
   NAME`. Nothing is lost, because the log needs no key. There is no
   recovery code yet (UI spec AC-4 waits for photo sync).

## Consequences

- One small header shared by the app and the server; no new dependency.
- PBKDF2 is weaker against GPUs than Argon2id. The 15-character minimum
  carries more of the load.
- The admin can read every user's training log. For two people who trust
  each other this is accepted. **Photos must not sync until ADR-020 is
  built**: they are the sensitive data, and they stay on the device.
- The web build has no threads: stretching the password blocks the page
  for a few seconds at sign-in.

## Alternatives considered

- Argon2id (libsodium) now — three cross-builds before the first sync.
- Encrypted log blob — then a forgotten password loses the server copy,
  and merge on the server stays impossible either way.

## Sources

- arc42 §8.8, §8.14; ADR-020.
- OWASP Password Storage Cheat Sheet (PBKDF2-HMAC-SHA256 work factor).
- NIST SP 800-63B-4 §3.1.1.2 (password length).

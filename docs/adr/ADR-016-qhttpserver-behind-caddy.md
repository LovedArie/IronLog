# ADR-016: QHttpServer behind Caddy on loopback

- **Status:** Accepted (2026-12-03, after F15 — see Consequences)
- **Date:** 2026-11-23
- **Deciders:** owner

## Context

TickTimer's hand-written HTTP parser needed hardening and caused bugs. Qt's HTTP Server module exists, but its docs say not to expose it to the internet.

## Decision

`ironlog-server` uses QHttpServer bound to 127.0.0.1:8081; Caddy is its only client and handles TLS and public traffic. **Proposed** until it is proven in F15.

## Consequences

- Less hand-written HTTP code.
- Satisfies Qt's "trusted environment" requirement.
- Fallback: TickTimer's parser (Risk R-17).
- **Accepted 2026-12-03 on evidence.** `ironlog-server` builds and passes
  `test_online` (the real process, two devices) on Qt 6.4 (Ubuntu 24.04 apt)
  and Qt 6.8 (CI, Linux and Windows). Behind Caddy 2.6.2 it was checked
  by hand: a forged `X-Forwarded-For` can't dodge the login brake, an
  oversized body never reaches it, and it keeps running.
- The API moved between Qt versions: `listen()` is gone in 6.8 and
  `bind()` returns `bool` there but `void` in 6.4. The server calls
  `QTcpServer::listen()` itself, then `bind()`, and ignores the result —
  the one form that compiles on both. Qt HTTP Server needs Qt WebSockets
  installed (TROUBLESHOOTING).

## Alternatives considered

- Copy TickTimer's hand-written server.

## Sources

- Qt HTTP Server — Limitations and Security: https://doc.qt.io/qt-6/qthttpserver-index.html

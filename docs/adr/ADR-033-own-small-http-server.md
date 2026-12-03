# ADR-033: A small own HTTP server on QTcpServer, not QHttpServer

- **Status:** Accepted
- **Date:** 2026-12-03
- **Deciders:** owner
- **Supersedes:** ADR-016

## Context

ADR-016 proposed Qt's HTTP Server module for `ironlog-server`, with
TickTimer's hand-written parser as the fallback (Risk R-17). When the
server was built (F15):

- Qt HTTP Server is not in the owner's Qt 6.11 install, so nothing could
  be tested on the PC.
- The box builds the server from Ubuntu's Qt packages. Their version is
  older, and the QHttpServer API changed between 6.4 and 6.8 (`listen`,
  after-request handlers). One source for both needs `#if` branches that
  cannot be tested here.
- The server only needs ten JSON endpoints behind Caddy.

## Decision

Write a small HTTP/1.1 server on `QTcpServer` (`server/HttpServer.*`, about
170 lines). It needs Qt Core and Qt Network only (`apt install
qt6-base-dev`). It stays behind Caddy on 127.0.0.1, as ADR-016 said.

It is strict on purpose: one request per connection, `Content-Length`
bodies only (chunked → 411), headers ≤ 16 KB, body ≤ 32 MB, a 20-second
timeout per connection, no file serving at all.

## Consequences

- The same source builds on the PC, in CI and on the box, from Qt 6.4 up.
- The live tests start the real program (`tests/sync/`), on every build.
- We own a parser again. It must never face the internet: `--bind` is
  127.0.0.1 by default and the banner warns for anything else.
- If the API grows (uploads of photos, streaming), look at QHttpServer again.

## Alternatives considered

- QHttpServer (ADR-016) — not installed, version differences, untestable here.
- A Python or Node server — a second language to deploy and keep patched.

## Sources

- ADR-016; Risk R-17.
- Rehearsal of the runbook in an Ubuntu 24.04 container, 2026-12-03.
- RFC 9112 (HTTP/1.1 message format).

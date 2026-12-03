# ADR-035: Phones without app stores — signed APK and a web app

- **Status:** Accepted
- **Date:** 2026-12-03
- **Deciders:** owner

## Context

The app must run on the owner's Android phone and on an iPhone. A Play
Store or App Store listing costs money, review time and, for the iPhone, a
Mac. A free Apple ID must re-sign a native app every 7 days.

## Decision

- **Android**: a signed APK, installed from
  `https://ironlog.<domain>/download/ironlog.apk` (sideload) and attached
  to the GitHub release. Package id `org.ironlog.app`.
- **iPhone and any browser**: the Qt for WebAssembly build at
  `https://ironlog.<domain>/app/`, added to the Home Screen from Safari.
  Same origin as the API, so no CORS.
- **Windows**: the `windeployqt` zip.

## Consequences

- No store account, no review, releases when we want.
- The signing key must never be lost: a new key cannot update the app.
- The web app needs the server to start (no service worker yet), and iOS
  may clear its storage after weeks unused. Sync is what makes that safe.
- Users must allow "install unknown apps" once on Android.

## Alternatives considered

- Play Store / App Store — cost, review, a Mac.
- A native iOS build re-signed weekly — not workable.

## Sources

- docs/rollout/04_android.md, 05_iphone_web.md (TickTimer field runs).
- docs/ANDROID.md, docs/WEB.md.

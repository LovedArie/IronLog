# Rollout — from "it builds" to "it's on the server and on phones"

> **What this is**: the runbook for shipping this app. It covers your server,
> Android phones and iPhones. Each file is one job you can finish in one
> sitting.
>
> **Read it when**: the app works on your PC and someone else should use it,
> and again on every release ([06](06_every_release.md)).
>
> **Why it looks like this**: [ADR-017](../adr/ADR-017-systemd-no-docker.md)
> and [ADR-033](../adr/ADR-033-own-small-http-server.md) (server),
> [ADR-035](../adr/ADR-035-phones-without-stores.md) (phones).

---

## The picture

![Deployment](../../diagrams/rendered/deployment.png)

Source: [`diagrams/deployment.puml`](../../diagrams/deployment.puml). Your
real version of this picture belongs in [arc42 §7](../arc42.md#7-deployment-view).

## The order

| # | File | When | Time | Costs |
|---|---|---|---|---|
| 1 | [Prove it locally](01_prove_it_locally.md) | Before anything else | ~30 min | Free |
| 2 | [New server](02_new_server.md) | Once per **box**. Skip if your box exists. | ~1 h | Domain ~$12/yr, VPS ~$5/mo |
| 3 | [Add the app to the server](03_add_app_to_server.md) | Once per **app** | ~1 h | Free |
| 4 | [Android](04_android.md) | Once per app, then each release | An evening the first time | Free |
| 5 | [iPhone (web app)](05_iphone_web.md) | Once per app, then each release | ~1 h + 20 min with the phone | Free |
| 6 | [Every release](06_every_release.md) | Every release | ~20 min | Free |

Every file ends steps with **STOP IF**: a result that means *don't continue,
write down what you saw*. A problem is cheaper on your desk than on
someone else's phone.

---

## Your values

Fill this table once per project. Every command in the runbooks uses these
names, so the commands work as you paste them.

| Variable | Meaning | Example | This project |
|---|---|---|---|
| `APP` | Short name: lowercase, no spaces. Names the service, its user, its folders and its subdomain. | `myapp` | `ironlog` |
| `PORT` | Loopback port. **Unique on the box.** [03 step 1](03_add_app_to_server.md#1-pick-the-name-and-the-port) finds a free one. | `8082` | `8082` (on the box: `8080` TickTimer, `8081` Financio) |
| `DOMAIN` | Your domain | `example.com` | `perryouy.com` → `https://ironlog.perryouy.com` |
| `SERVER` | The box's IP address | `203.0.113.10` | the box TickTimer runs on (`nslookup ironlog.perryouy.com`) |
| `PKG` | Android package id | `org.myapp.app` | `org.ironlog.app` (`android/AndroidManifest.xml`) |

**Loopback port** (address only the box sees): `127.0.0.1:<port>`.

Paste the matching block at the start of every terminal session, with
**your** values:

**On the box (bash)**

```sh
APP=myapp
PORT=8082
DOMAIN=example.com
```

**On your PC (PowerShell)**

```powershell
$APP = "myapp"
$PORT = "8082"
$DOMAIN = "example.com"
$SERVER = "203.0.113.10"
$PKG = "org.myapp.app"
```

> **Why the PowerShell commands quote everything and use `${…}`**: in
> PowerShell, `$SERVER:` is read as a drive-style name and breaks `scp`.
> `"root@${SERVER}:…"` works in both shells.

> **The examples below say `myapp`.** For IronLog, paste `ironlog`, `8082`
> and `org.ironlog.app`. The files the commands copy are in
> [`deploy/`](../../deploy/README.md).
>
> **What was rehearsed**: 02 §D–§F and 03 steps 3–6 and 9 ran in an Ubuntu
> 24.04 container on 2026-12-03 (Qt 6.4.2, Caddy 2.6.2). No real box, no
> real phone yet: the first real run is still a test.

---

## Rules that never change

| # | Rule | Why (one line) |
|---|---|---|
| 1 | **One subdomain per app**: `myapp.example.com`, never the bare domain. | A second app later is a new file, not a move. ADR-017. |
| 2 | **The origin never changes.** | Browsers keep the web app's data under its origin. Move it and the user's data "vanishes". |
| 3 | **Your server binds `127.0.0.1`.** Only Caddy faces the internet. | Caddy parses every request before your code sees it. |
| 4 | **Caddy serves the files** (APK, web app). Your server never does. | Serving files means parsing paths; a `../` bug hands out the disk. |
| 5 | **Every server takes `--bind`, `--port`, `--data` and answers `GET /version`.** | Same unit file for every app; `/version` proves which build is live. |
| 6 | **Verify on the wire, not in the config.** A deploy is done when the response is measured. | TickTimer's config said "compress"; the wire said 24 MB for ten days. |
| 7 | **Every copy of an artifact gets updated.** The APK has two homes. | One stale home looks exactly like a finished release. |
| 8 | **A backup counts only after you've restored it.** | The restore is also how you move to a new box. |

**Origin** (where a page comes from): scheme + host + port, e.g.
`https://myapp.example.com`.
**Artifact** (a built thing you ship): the APK, the `.wasm` folder, the
server binary.

---

## Deploy log

One row per deploy. This is how you'll know, months later, what is live.

| Date | Version | What went where | Proof (what you measured) | Notes |
|---|---|---|---|---|
| | | | | |

---

## Sources

- Your TickTimer repo: `docs/ROLLOUT.md` (Stages 0–5, the field runs of
  Aug–Sep 2026), `docs/design-addendum-deployment.md` §A–§H,
  `docs/ANDROID.md`, `docs/WEB.md`, `deploy/`.
- Your IronLog repo: ADR-016, ADR-017, `docs/arc42.md` §7.
- Bass, Clements, Kazman, *Software Architecture in Practice* (4th ed.),
  Ch. 5 §5.4 — deployability tactics. This runbook uses three of them:
  *script deployment commands* (the paste-ready commands), *roll back*
  (keep the previous APK; keep `Caddyfile.before-sites`), and
  *package dependencies* (OpenSSL inside the APK).

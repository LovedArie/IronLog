# deploy/ — the files that put an app on the box

> **What this is**: the examples the rollout runbook copies onto the server.
> **Read it when**: you follow [docs/rollout](../docs/rollout/README.md).

| File | Goes to | Used in |
|---|---|---|
| `Caddyfile.main.example` | `/etc/caddy/Caddyfile` | 02 §E, once per box |
| `myapp.caddy.example` | `/etc/caddy/sites/<app>.caddy` | 03 step 6, once per app |
| `myapp.service.example` | `/etc/systemd/system/<app>.service` | 03 step 5, once per app |
| `app-backup.sh` | `/usr/local/bin/app-backup` | 02 §F, once per box |
| `app-backup@.service.example`, `app-backup@.timer.example` | `/etc/systemd/system/` | 02 §F, once per box |

`myapp`, `MYAPP_PORT` and `example.com` are placeholders. The runbook
replaces them with `sed`. For IronLog: `ironlog`, `8082`, `perryouy.com`.

**Not tested on a real box yet.** These files were written with the app,
on a PC. The first run of 02 and 03 is the test: check every **STOP IF**.

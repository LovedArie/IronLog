# Rollout — from "it's on GitHub" to "phone and PC share one log"

> **What this is:** the steps, in order, to run IronLog on your Windows PC and
> your Android phone, linked through your server. Modelled on TickTimer's
> ROLLOUT, with its lessons paid for in advance.
> **Read it when:** you're about to try the `online` branch, or something in
> sync looks wrong.

**Do the stages in order.** Each one costs nothing new and can be stopped at
any time. Each ends with **STOP IF** — a sign that means "don't go on,
report this instead" ([how](#if-you-send-a-report)).

| Stage | What | Needs | Time |
|---|---|---|---|
| 0 | The app on your PC | Qt Creator | 30–60 min |
| 1 | Two windows, one log — no phone, no VPS | Qt HTTP Server module | 20 min |
| 2 | Your Android phone, on your Wi-Fi | Android kit, a USB cable | an evening |
| 3 | The server on your VPS, beside TickTimer | SSH, Cloudflare DNS | ~1 hour |
| 4 | Phone ↔ PC through the VPS | stages 2 and 3 | 20 min |
| 5 | Your partner joins | an invite code | 15 min |

**No new server.** IronLog runs on the same Hetzner box as TickTimer
([ADR-017](adr/ADR-017-systemd-no-docker.md)). One Caddy serves both apps and
picks one by the name in the address (TickTimer ROLLOUT §2i). Buying a second
server adds about $20 a month for nothing.

---

## Before any of it: which IronLog are you running?

TickTimer lost an hour twice to testing an old copy. IronLog has two copies
on a PC:

| Copy | What it is | Changes when |
|---|---|---|
| Qt Creator's build (`build/…/IronLog.exe`) | what you just compiled | every build |
| The release zip (`IronLog-v0.x.y-windows.zip`) | a **snapshot** | only when you unzip a new one |

**Check before you conclude anything:** *Settings → bottom → IronLog
"Version 0.7.0"*. If it doesn't match what you just built, you're testing
the past.

---

## Stage 0 — The app on your PC

The `qml-app` branch was built in one pass and only checked by headless
screenshots. Nobody has clicked through it yet. Start there: a broken screen
is much cheaper to find on your own desk.

- [ ] `git fetch` and `git switch online` (it contains `qml-app`).
- [ ] Build and run in Qt Creator (README → Build and run).
- [ ] Go through first run. Log a set, edit it, undo it.
- [ ] Close and reopen: is everything still there?
- [ ] For each line in the BACKLOG status table that works for you, delete it
      ([BACKLOG — Status](BACKLOG.md#status-on-branch-qml-app-2026-12-03)).

**STOP IF** the app forgets anything after a restart, or crashes. Nothing
after this matters until the log is safe on one device.

---

## Stage 1 — Two windows, one log (no phone, no VPS)

A "device" is just a log file plus its account file (`ironlog.account.json`
beside it). So two app windows with two `--data` files are two devices.
This is exactly what `test_online` does automatically; here you check the
screens.

### 1a. Build the server too

- [ ] **Qt Maintenance Tool → your Qt version → Additional Libraries →
      Qt HTTP Server** *and* **Qt WebSockets**. HTTP Server needs WebSockets;
      without it CMake says "Qt HTTP Server not found"
      ([TROUBLESHOOTING](TROUBLESHOOTING.md)).
- [ ] Re-configure in Qt Creator. The targets now include `ironlog-server`
      and `test_online`.
- [ ] Run the tests: `ctest --test-dir <build> --output-on-failure`.
      `online` starts the real server and syncs two devices through it.

### 1b. Start the server, open two windows

From the Qt command prompt (Qt's DLLs are on its PATH), in the build folder:

```
start "IronLog server" ironlog-server --invite test --data %TEMP%\ironlog-server
start "" IronLog --data %TEMP%\phone.json
start "" IronLog --data %TEMP%\pc.json
```

The server's window prints `listening on 127.0.0.1:8081`. Leave it open.

- [ ] Window 1: first run → *Keep your log in sync?* → **Join with an
      invite**. Invite `test`, username `arie`, a 15+ character password,
      server `http://localhost:8081`.
      *Type the `http://`* — without it the app assumes `https://`, which a
      server on your PC doesn't speak.
- [ ] Finish window 1's first run (goal, days…), so the account has a plan.
- [ ] Window 2: first run → *I have an account* → sign in as `arie`. Set-up
      should **end by itself**: the plan comes from the server.
- [ ] Log a set in window 1. In window 2: *Settings → Account & sync →
      Sync now*. The set is there.
- [ ] Delete it in window 2, sync both. Gone in both.
- [ ] Log a set in window 1, sync, then **Undo** it, sync both. It must not
      come back ([ADR-034](adr/ADR-034-every-edit-is-new.md)).
- [ ] Close the server window. *Sync now* → "Offline". Start it again →
      *Try again* → "Synced".

**STOP IF** a record disappears that you didn't delete, or an undone one
comes back. That's the one thing sync must never do.

These were throwaway files: delete `%TEMP%\phone.*`, `%TEMP%\pc.*` and
`%TEMP%\ironlog-server` afterwards.

---

## Stage 2 — Your Android phone, on your Wi-Fi

Follow **[ANDROID.md](ANDROID.md)** for the one-time setup and the signed
APK. Then:

- [ ] Start the server so the phone can reach it (still on your PC):
      `ironlog-server --bind any --invite test --data %TEMP%\ironlog-server`.
      The banner lists your PC's Wi-Fi address, e.g. `http://192.168.1.20:8081`.
      Windows may ask to allow it through the firewall: **Private networks**.
- [ ] On the phone: first run → **Join with an invite** with the server
      address from the banner (with `http://`). Use **your real username**:
      the phone's log stays bound to the first account that signs in on it.
- [ ] Log a set, then *Account & sync → Sync now*. Check the server folder:
      `logs\arie.json` exists.
- [ ] Turn Wi-Fi off, log a set, turn it on, switch away from the app and
      back. It syncs by itself.

**STOP IF** "Can't reach the server" with the right address, and the PC
browser *does* open `http://192.168.1.20:8081/version`. That's the
OpenSSL/permissions family from TickTimer (ANDROID.md §If something goes
wrong), not your network.

---

## Stage 3 — The server on your VPS, beside TickTimer

Same box, same pattern as TickTimer, one row different:

| | TickTimer | IronLog |
|---|---|---|
| Address | `ticktimer.<domain>` | `ironlog.<domain>` |
| Port (loopback) | 8080 | **8081** |
| User / data | `ticktimer` · `/var/lib/ticktimer` | `ironlog` · `/var/lib/ironlog` |
| Unit | `ticktimer.service` | `ironlog.service` |
| Backup | 03:00 → `/var/backups/ticktimer` | 03:30 → `/var/backups/ironlog` |

### 3a. The name

- [ ] Cloudflare → your domain → DNS → **Add record**: type `A`, name
      `ironlog`, the VPS's IPv4 (the same as TickTimer's record), proxy
      **DNS only** (grey cloud), like TickTimer's.
- [ ] Wait until `nslookup ironlog.<domain>` answers with that IP. Caddy
      needs it to get the certificate.

### 3b. Build the server on the box

```sh
ssh root@YOUR.SERVER.IP
apt install -y build-essential cmake git qt6-base-dev qt6-httpserver-dev qt6-websockets-dev
git clone -b online https://github.com/LovedArie/IronLog.git ~/IronLog
cd ~/IronLog
cmake -S . -B build-server -DIRONLOG_BUILD_APP=OFF -DIRONLOG_BUILD_TESTS=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-server --target ironlog-server
install -m 755 build-server/ironlog-server /usr/local/bin/ironlog-server
ironlog-server --version          # ironlog-server 0.7.0
```

The server-only build is the core plus four small files: seconds, not
minutes. `qt6-websockets-dev` is not optional (see 1a).

### 3c. Run it as a service

```sh
useradd -r -s /usr/sbin/nologin ironlog
mkdir -p /var/lib/ironlog && chown ironlog:ironlog /var/lib/ironlog && chmod 700 /var/lib/ironlog
cp deploy/ironlog.service.example /etc/systemd/system/ironlog.service
nano /etc/systemd/system/ironlog.service      # change --invite CHANGE-ME
systemctl daemon-reload && systemctl enable --now ironlog
journalctl -u ironlog -n 10 --no-pager        # "listening on 127.0.0.1:8081"
```

### 3d. Add IronLog's block to Caddy

**Add, don't replace.** `/etc/caddy/Caddyfile` already holds TickTimer's block.
(If you've already split it into `/etc/caddy/sites/*.caddy` with the
project template's rollout 02 §E2, copy the block to
`/etc/caddy/sites/ironlog.caddy` instead of appending.)

```sh
cp /etc/caddy/Caddyfile /etc/caddy/Caddyfile.before-ironlog
cat deploy/Caddyfile.ironlog.example >> /etc/caddy/Caddyfile
nano /etc/caddy/Caddyfile        # in the new block: ironlog.example.com → ironlog.<domain>
caddy validate --config /etc/caddy/Caddyfile
mkdir -p /var/www/ironlog
systemctl reload caddy
```

- [ ] `curl -s https://ticktimer.<domain>/version` still answers.
      **TickTimer must not notice any of this.**

### 3e. The firewall both apps were missing

TickTimer's ROLLOUT left this open (`ufw` inactive). Do it now, for both.
**Allow SSH first**, or you lock yourself out:

```sh
ufw allow OpenSSH
ufw allow 80/tcp
ufw allow 443/tcp
ufw enable
ufw status
```

### 3f. Prove it from outside

On your phone, **on mobile data, not Wi-Fi**:

- [ ] `https://ironlog.<domain>/version` → `{"api":1,"ok":true,"server":"0.7.0"}`
- [ ] `http://ironlog.<domain>:8081/version` → **times out**.
- [ ] `https://ticktimer.<domain>/version` → still answers.

**STOP IF** port 8081 answers from outside. Qt's own docs say Qt HTTP
Server must not face the internet; Caddy is its only client.

### 3g. Backups, on day one

```sh
install -m 755 deploy/ironlog-backup.sh /usr/local/bin/ironlog-backup
cp deploy/ironlog-backup.service.example /etc/systemd/system/ironlog-backup.service
cp deploy/ironlog-backup.timer.example   /etc/systemd/system/ironlog-backup.timer
systemctl daemon-reload
systemctl enable --now ironlog-backup.timer
systemctl start ironlog-backup.service
journalctl -u ironlog-backup -n 5 --no-pager
```

- [ ] **Restore it once**, into a scratch folder, before you trust it:

```sh
mkdir -p /tmp/restore-test
tar -xzf "$(ls -1t /var/backups/ironlog/ironlog-*.tar.gz | head -1)" -C /tmp/restore-test
ls -l /tmp/restore-test/ironlog/ && rm -rf /tmp/restore-test
```

- [ ] Off the box, from PowerShell on your PC (until a NAS does it):

```powershell
mkdir "$env:USERPROFILE\Backups\ironlog" -Force
scp root@YOUR.SERVER.IP:/var/backups/ironlog/*.tar.gz "$env:USERPROFILE\Backups\ironlog\"
```

---

## Stage 4 — Phone and PC through the VPS

### 4a. Put your server in the builds

So nobody ever types the address:

- [ ] Qt Creator → Projects → your kits (Desktop **and** Android) → CMake →
      add `IRONLOG_DEFAULT_SERVER` = `ironlog.<domain>`. Re-configure, build.
- [ ] GitHub → IronLog → Settings → Secrets and variables → Actions →
      **Variables** → `IRONLOG_SERVER` = `ironlog.<domain>`. The Release
      button's zip then has it too.

### 4b. The PC first

Your real log (not a `--data` test file):

- [ ] *Settings → Account & sync → Join with an invite* → the invite from
      3c, your username, a new 15+ character password (keep it in a
      password manager).
- [ ] On the box: `ls -l /var/lib/ironlog/logs/` — `arie.json`, written
      just now, not tiny. **Check the server, not the screen** (TickTimer's
      dialog said "synced" for two days while the server held nothing).

### 4c. Then the phone

The phone is still signed in to your PC's test server from Stage 2.

- [ ] *Account & sync → Sign out of this phone*. The log stays.
- [ ] *Sign in* to `ironlog.<domain>` as the same username.
- [ ] The phone's sets go up, the PC's come down. *Sync now* on the PC.
      Both show the same week.

Moving between servers is safe on purpose: the app always **merges** the
server's copy and never adopts it. An empty new server can't empty a
device; it gets everything uploaded (TickTimer ROLLOUT §2f, tested in
`test_online`).

**STOP IF** the two devices disagree after both said "Synced". Send both
`ironlog.json` files and `/var/lib/ironlog/logs/arie.json`.

---

## Stage 5 — Your partner joins

- [ ] Give her the invite code and the APK link:
      `https://ironlog.<domain>/download/ironlog.apk` (ANDROID.md §Publish).
- [ ] On **her** phone: first run → *Join with an invite* → **her own**
      username. Her log, levels and photos are separate from yours.
- [ ] Never sign in to each other's phone. The app refuses anyway: a
      device's log belongs to the first account that signed in on it.
- [ ] Change the invite code whenever you like (edit the unit, `systemctl
      restart ironlog`). It only gates *joining*, never signing in.

---

## When something happens later

### A phone is lost

Sign it out from another device: *Account & sync → Devices → that phone →
Sign out*. It can't sync any more; whoever has it still has the copy on it.

### Someone forgot their password

There's no recovery code yet (it comes with photo encryption, F21). The
server admin resets the account; nothing is lost, because every signed-in
device holds the whole log.

```sh
systemctl stop ironlog
cp /var/lib/ironlog/accounts.json /root/accounts.json.before-reset
nano /var/lib/ironlog/accounts.json     # delete that user's entry
systemctl start ironlog
```

They then *Join* again with the **same username** and a new password. Their
log on the server stays and continues. Do it while they're with you: a freed
username can be taken by anyone holding the invite.

### A new app version

The server only stores the log; it doesn't care which app version wrote it.
But an older app refuses a log written by a newer one ("Update this app;
nothing was changed") rather than overwrite what it can't read. So update
the phone and the PC together.

### Updating the server

```sh
cd ~/IronLog && git pull
cmake --build build-server --target ironlog-server
install -m 755 build-server/ironlog-server /usr/local/bin/ironlog-server
systemctl restart ironlog
curl -s https://ironlog.<domain>/version
```

A restart signs every app out of its *session*; each gets a new one by
itself with its device token. Nobody types a password.

---

## What's still missing, so you're not surprised

| Missing | Effect | Backlog |
|---|---|---|
| Web app for iPhone | Android and Windows only for now | I7 |
| Signed APK from CI | You build the signed APK in Qt Creator; CI only proves it builds | I7 |
| Deploy from GitHub | Stage 3's "Updating the server" is by hand | I6 |
| Photos sync | Photos stay on the device they were taken on | F21 |
| Recovery code | A forgotten password needs the admin | F21 |
| Notifications | Nothing reminds you; open the app | Later |

---

## If you send a report

The files are the evidence; a description of them is not.

- The window's *Settings → Version*.
- *Account & sync*: a screenshot.
- Both devices' `ironlog.json` (and `ironlog.account.json` — it holds a
  device token: send it only to yourself, or delete the token line).
- On the box: `journalctl -u ironlog -n 50 --no-pager` and
  `ls -l /var/lib/ironlog/logs/`.

# Building IronLog for Android

> **What this is:** the one-time setup and the every-time steps to put
> IronLog on an Android phone, with TickTimer's first-run lessons built in.
> **Read it when:** [ROLLOUT](ROLLOUT.md) Stage 2, or when you hand the app
> to someone.

CI already proves the Android build compiles and packs (the `android` job in
`ci.yml`, Qt 6.8, an **unsigned** APK). What only you can do: sign it with
your own key, and run it on a real phone.

---

## 1. One time: the Android kit

1. **Qt Maintenance Tool** → your Qt version → tick **Android**. Also tick
   **Qt HTTP Server** + **Qt WebSockets** for the desktop kit, if you haven't
   (the server in ROLLOUT Stage 1).
2. **Qt Creator → Preferences → Devices → Android → Set Up SDK.** It
   downloads the SDK, the build tools and the NDK.

| Your Qt | JDK | NDK |
|---|---|---|
| 6.11 (yours) | 21+ | 27.2.12479018 |
| 6.8 (CI) | 17 | 26.1.10909125 (r26b) |

3. **OpenSSL** — same page: **Download OpenSSL**. Without it the APK builds,
   installs and runs, and then every `https://` request fails as "Can't reach
   the server". TickTimer lost an evening to that. Here, `CMakeLists.txt`
   refuses to configure without it, naming this fix. It looks in
   `<Android SDK>/android_openssl`; elsewhere, set
   `IRONLOG_ANDROID_OPENSSL=<folder>` in the kit's CMake settings.

## 2. One time: the phone

*Settings → About phone → tap Build number 7 times* → *Developer options →
USB debugging* on. Plug it in, accept the "Allow USB debugging?" prompt.

## 3. One time, ever: your signing key

**The key matters more than the build.** Android only updates an app with
an APK signed by the **same key**. A different key means uninstalling first,
and uninstalling deletes the log on the phone (whatever didn't sync yet).

- [ ] Qt Creator → Projects → Android kit → Build → **Build Android APK** →
      Application Signature → **Create…** Keystore `ironlog-release.keystore`,
      alias `ironlog`, validity 10000 days.
- [ ] Keep the keystore **out of the repo** and back it up somewhere private
      (password manager + a USB stick). Losing it = everyone reinstalls.

## 4. Every time: build and install

1. Kit: **Android Qt 6.x arm64-v8a**, build type **Release**.
2. *Build Android APK* → **Sign package** ticked → your keystore.
3. Build. The file name must say **signed**:
   `…/android-build/build/outputs/apk/release/android-build-release-signed.apk`.

> **Re-configuring CMake can untick "Sign package".** The output then says
> `…-unsigned.apk` and won't install. Check the name before copying it
> anywhere (TickTimer, 2026-08-22).

4. Install over USB (fast, upgrades in place, keeps the log):

```
adb install -r path\to\android-build-release-signed.apk
```

The browser route (§5) is how *other* people install it; for your own
phone USB is quicker and never sticks at "downloading 100 %".

## 5. Publish it for others

Two homes, and they are **not linked** — TickTimer once served a three-week-
old APK because only one was updated:

- [ ] The VPS, which the app and this doc point people to:

```sh
cd /var/www/ironlog
mv -f ironlog.apk ironlog-previous.apk 2>/dev/null   # rollback = one mv
scp …/android-build-release-signed.apk root@YOUR.SERVER.IP:/var/www/ironlog/ironlog.apk
chmod 644 /var/www/ironlog/ironlog.apk
```

- [ ] The GitHub Release (when there is one for this version).
- [ ] Same key as last time? `apksigner verify --print-certs ironlog.apk` on
      both the new and the old file: the SHA-256 digests must match.

On the other phone: open `https://ironlog.<domain>/download/ironlog.apk`,
tap it, allow "Install unknown apps" for the browser once.

## 6. What's fixed in the build

| Setting | Value | Why |
|---|---|---|
| Package name | `io.github.lovedarie.ironlog` | Android tells apps apart by it. Changing it = a second app with an empty log |
| Version code | from `project(VERSION)`: 0.7.0 → 700 | must only go up; never typed by hand |
| Min SDK | 28 (Android 9) | |
| Target SDK | 34 | 35+ forces edge-to-edge: the app would draw under the status bar until someone adds safe-area handling |
| Pictures | inside the APK (`IRONLOG_BUNDLE_ASSETS` ON) | a phone has no source folder to read them from |
| Clips | only if your Android kit has Qt Multimedia | otherwise the still picture |

## If something goes wrong

| Symptom | Likely cause | Check |
|---|---|---|
| "Can't reach the server" with the right address | OpenSSL not packed (https only), or the server not on `--bind any` (Wi-Fi tests) | `unzip -l app.apk \| findstr libssl`; the server banner says where it listens |
| "That server address doesn't look right" | a typo, or a path in it | just the name: `ironlog.example.com` |
| Install fails: "package conflicts" | a different signing key | §3 — `apksigner verify --print-certs` both APKs |
| Install fails silently | the APK is `-unsigned` | §4 note |
| Nothing syncs, no error | the phone is signed out (another device signed it out) | *Account & sync* says so |

Logs from the phone while it runs: `adb logcat -s IronLog qml Qt` (or all of
`adb logcat` filtered on `ironlog`).

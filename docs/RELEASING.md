# Releasing IronLog

> **What this is**: the release routine, with a proof point per step.
> Same idea as TickTimer (the owner's earlier Qt timer app, with its own sync server on the same VPS)'s `GITHUB.md`, but the build and packaging are
> done by GitHub Actions instead of a script on your PC.

---

## The pipelines

| Workflow | File | Runs when | Does |
|---|---|---|---|
| **CI** | `.github/workflows/ci.yml` | every push to `main`, every pull request | Core-only build (no Qt) · sync server on Ubuntu's Qt 6.4, started once · Linux + Qt 6.8 build, all tests, app screenshot · Windows + Qt 6.8 LTS MinGW build and tests |
| **Release** | `.github/workflows/release.yml` | a tag like `v0.7.1` is pushed, **or** the *Run workflow* button | Checks tag = `project(VERSION)` · builds the Windows zip (app + `ironlog-server.exe`, smoke-tested with no Qt on PATH), the signed Android APK, the web app and the Linux sync server · publishes a GitHub Release with all four and `SHA256SUMS.txt` |

See them run: repo → **Actions** tab.

### What a release holds

| File | For |
|---|---|
| `IronLog-vX-windows.zip` | Windows: unzip, run `IronLog.exe` |
| `IronLog-vX-arm64-v8a.apk` | Android phones (sideload, docs/rollout/04) |
| `IronLog-vX-web.tar.gz` | The web app folder for the box (iPhone route, docs/rollout/05) |
| `ironlog-server-vX-ubuntu24.04-x86_64.tar.gz` | The sync server and the `deploy/` files. Needs `apt install libqt6network6` on the box |

### The signing key (once)

The APK is signed in the workflow with the owner's key, kept as repository
secrets: **Settings → Secrets and variables → Actions → New repository secret**.

| Secret | Value |
|---|---|
| `IRONLOG_KEYSTORE_B64` | the keystore file as base64 (command below) |
| `IRONLOG_KEYSTORE_PASS` | its password |
| `IRONLOG_KEY_ALIAS` | the name of the key in it |
| `IRONLOG_KEY_PASS` | only if the key has its own, different password |

```powershell
[Convert]::ToBase64String([IO.File]::ReadAllBytes("C:\path	o\your.jks")) | Set-Clipboard
```

Without the secrets a release **stops** before it publishes: an APK signed
with another key can't update the app people already installed.

### Rehearsal

The *Run workflow* button has a **publish** switch. Off = everything is built
and kept under the run's **Artifacts**, but no tag and no release are made
(the APK then carries a throw-away debug key if the secrets are missing).
From a terminal: `gh workflow run release.yml --ref <branch> -f version=0.7.1 -f publish=false`.

---

## Cutting a release

1. **Bump the version** in `CMakeLists.txt` → `project(IronLog VERSION 0.2.0 …)`.
   *Proof:* `grep -n "VERSION 0" CMakeLists.txt` shows the new number.
2. **Commit and push** to `main`.
   *Proof:* CI is green on that commit (Actions tab, or the badge in the README).
3. **Start the release** — either way works:
   - **Button (no git needed, works from a phone):** repo → **Actions** →
     **Release** → **Run workflow** → type `0.2.0` → **Run workflow**.
     The workflow creates the `v0.2.0` tag itself, on the commit it tested.
   - **Tag from your PC:**
     ```bash
     git tag v0.2.0
     git push origin v0.2.0
     ```
   *Proof:* the **Release** workflow starts in the Actions tab.
4. **Wait for the release job** (~5 min). It refuses to publish if the
   version and `CMakeLists.txt` disagree, if the version isn't `X.Y.Z`, or
   (button) if that tag already exists — fix and start again.
   *Proof:* `https://github.com/LovedArie/IronLog/releases/latest` shows
   `IronLog-v0.2.0-windows.zip`.
5. **Download it yourself** and run `IronLog.exe` on your PC.
   *Proof:* *Help → About* shows the new version.

### If a tag was wrong

```bash
git tag -d v0.2.0                 # delete locally
git push origin :refs/tags/v0.2.0 # delete on GitHub
```
Then delete the draft/failed release on GitHub if one was created, fix, and tag again.

---

## Coming later

| Milestone | Added to the Release workflow |
|---|---|
| v0.3 | Android APK (signing key from repo secrets), web (WASM) bundle |
| v0.5 | Deploy server + web files to the VPS over SSH, then fail unless `GET https://ironlog.<domain>/version` answers the new version (backlog I6) |

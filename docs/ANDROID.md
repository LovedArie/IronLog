# IronLog on Android

> **What this is:** how the Android APK is built, what was changed to make it
> work, and the traps we hit. Day-to-day git work: [DEVELOPING.md](DEVELOPING.md).

---

## 1. What you need (Windows)

| Tool | Version | Where it is on this PC |
|---|---|---|
| Qt, desktop kit | 6.11.1 MinGW | `C:\Qt\6.11.1\mingw_64` |
| Qt, Android kit | 6.11.1 | `C:\Qt\6.11.1\android_arm64_v8a` (phones), `android_x86_64` (emulator) |
| Android SDK | platform 35/36, build-tools | `%LOCALAPPDATA%\Android\Sdk` |
| Android NDK | 27.2.12479018 | `…\Sdk\ndk\27.2.12479018` |
| JDK | **21** (not 25) | `%LOCALAPPDATA%\Programs\Eclipse Adoptium\jdk-21…` |
| OpenSSL for Android | KDAB `android_openssl` | `…\Sdk\android_openssl` |
| Ninja, CMake 3.21+ | any | on the `PATH` |

Qt Creator installs most of it: *Preferences → Devices → Android → Set Up SDK*.
The same page has **Android OpenSSL settings → Download OpenSSL**. Or by hand:

```bash
git clone https://github.com/KDAB/android_openssl "%LOCALAPPDATA%\Android\Sdk\android_openssl"
```

---

## 2. Build the APK

```bat
tools\build-android.bat              :: arm64-v8a, for real phones  -> build-android\
tools\build-android.bat x86_64       :: for the emulator            -> build-android-x86_64\
```

The script prints the APK path at the end, for example
`build-android\IronLog-0.6.0-arm64-v8a-DEBUGKEY.apk` (about 45 MB).

What the script does, as plain commands:

```bat
set JAVA_HOME=%LOCALAPPDATA%\Programs\Eclipse Adoptium\jdk-21.0.12.101-hotspot
set QT_ANDROID_KEYSTORE_PATH=...   (see "Signing")

C:\Qt\6.11.1\android_arm64_v8a\bin\qt-cmake.bat -S . -B build-android -G Ninja ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DQT_HOST_PATH=C:\Qt\6.11.1\mingw_64 ^
    -DANDROID_SDK_ROOT=%LOCALAPPDATA%\Android\Sdk ^
    -DANDROID_NDK_ROOT=%LOCALAPPDATA%\Android\Sdk\ndk\27.2.12479018 ^
    -DANDROID_OPENSSL_DIR=%LOCALAPPDATA%\Android\Sdk\android_openssl ^
    -DQT_ANDROID_SIGN_APK=ON
cmake --build build-android --target apk
```

A first build takes about 3 minutes. Gradle downloads its own files the first
time, so it needs the internet once.

### Signing

| You set | The APK is signed with | Good for |
|---|---|---|
| nothing | Android's **debug** key (`%USERPROFILE%\.android\debug.keystore`) | your own phone, the emulator |
| `IRONLOG_KEYSTORE`, `IRONLOG_KEYSTORE_PASS`, `IRONLOG_KEY_ALIAS` | **your** key | a release |

`IRONLOG_KEY_PASS` is optional: set it when the key has its own password.

The script says loudly which key it used, and a debug-signed file has
`DEBUGKEY` in its name. **Never release a `DEBUGKEY` APK.** Everybody has that
key, and Android will not update a debug-signed app with a release-signed one
(the user must uninstall first and loses the data).

**The keystore never goes into git.** `.gitignore` refuses `*.jks` and
`*.keystore`. Keep the file and its password outside the repo (CI: repo
secrets). Lose the key and you can never update the app again for the people
who have it — keep a backup.

### Install and run

```bat
adb install -r build-android\IronLog-0.6.0-arm64-v8a-DEBUGKEY.apk
adb shell am start -n org.ironlog.app/org.qtproject.qt.android.bindings.QtActivity
adb logcat --pid=<pid from "adb shell pidof org.ironlog.app">
```

Emulator (needs the `x86_64` build):

```bat
%LOCALAPPDATA%\Android\Sdk\emulator\emulator -list-avds
%LOCALAPPDATA%\Android\Sdk\emulator\emulator -avd <name> -gpu host
adb exec-out screencap -p > shot.png
```

---

## 3. What was changed for Android

| Where | What | Why |
|---|---|---|
| `CMakeLists.txt`, two `if(ANDROID)` blocks | pictures bundled, tests off, package name, version, OpenSSL | see below |
| `android/AndroidManifest.xml` | Qt's template + label, icon, portrait, `INTERNET` | the APK's identity |
| `android/res/mipmap-*/ic_launcher.png` | the launcher icon | made by `tools/make_android_icon.py` |
| `src/app/main.cpp`, `#ifdef Q_OS_ANDROID` | leave at once when the app quits | trap 4 |
| `ui-qml/Main.qml` | the back shortcut is off at the root | trap 3 |
| `tools/build-android.bat` | one command to build and sign | section 2 |

- **Package:** `org.ironlog.app`. Label: **IronLog**. Portrait only.
- **Version: one place.** `project(IronLog VERSION 0.6.0)` in `CMakeLists.txt`.
  CMake gives it to the APK: `versionName` = `0.6.0`,
  `versionCode` = major × 10000 + minor × 100 + patch = `600`.
  Never type a version in the manifest.
- **Pictures:** `IRONLOG_BUNDLE_ASSETS` is always ON for Android. A phone has no
  `assets/` folder beside the app, so the pictures live inside the app as Qt
  resources (`:/assets/…`). `App::howUrl()` and friends already handle that.
- **OpenSSL:** Android gives apps no OpenSSL, and Qt needs it for HTTPS. The
  APK carries `libssl_3.so` and `libcrypto_3.so` from KDAB's `android_openssl`.
  If CMake can't find that folder, **configure stops with an error**. Better
  than an app that builds and then can't sync.
- **Full screen and safe areas:** nothing to do. On Android the window always
  fills the screen (the 390 × 844 in `Main.qml` is only the desktop size), and
  Qt 6.11 keeps the window between the status bar and the navigation bar.
- **Data:** `QStandardPaths::AppDataLocation` is `/data/data/org.ironlog.app/files/`.
  It survives an app update. It is deleted when the app is uninstalled.
- **Back button:** sheet → screen → Today tab → leave the app.

Check the APK:

```bash
unzip -l IronLog-…​.apk | grep -E "libssl_3|libcrypto_3|libIronLog"
%LOCALAPPDATA%\Android\Sdk\build-tools\36.0.0\apksigner.bat verify --print-certs IronLog-….apk
%LOCALAPPDATA%\Android\Sdk\build-tools\36.0.0\aapt2.exe dump badging IronLog-….apk
```

---

## 4. Traps we hit

### 1. Emulator with software graphics: the screen is torn into triangles

**PROBLEM** — On the emulator the app starts, but cards are half drawn, text
from another screen shows through, buttons are striped.

**CAUSE** — The emulator ran with `-gpu swiftshader_indirect` (software
OpenGL). Qt Quick's renderer and SwiftShader don't agree. The app is fine.

**FIX** — Start the emulator with `-gpu host`.

### 2. A Release APK that is not signed does not install

**PROBLEM** — `-DCMAKE_BUILD_TYPE=Release` without signing gives
`android-build-release-unsigned.apk`. `adb install` refuses it.

**FIX** — Always sign. The script signs with the debug key when no release key
is set (`-DQT_ANDROID_SIGN_APK=ON` + the `QT_ANDROID_KEYSTORE_*` variables —
androiddeployqt reads them itself, so no password is on a command line).

### 3. The back button did nothing on the Today tab

**PROBLEM** — Back closed sheets and screens, but on the Today tab it did
nothing. The app could not be left with Back.

**CAUSE** — `Shortcut { sequences: ["Esc", "Back"] }` takes the key every
time, also when there is nothing to go back to. Android then never sees it.

**FIX** — The shortcut is `enabled` only when a sheet or screen is open or the
tab is not Today. At the root the key goes to Android, which closes the app.

### 4. A crash report on every quit

**PROBLEM** — logcat after leaving the app:
`FORTIFY: pthread_mutex_lock called on a destroyed mutex` and `SIGABRT` in
thread `hwuiTask0`. The user sees nothing, but it is a crash in the statistics.

**CAUSE** — After `main()` returns, Qt calls `exit()`. That destroys global
objects while Android's drawing threads still use them.

**FIX** — `main.cpp`, Android only: `std::atexit([] { _exit(0); })`. The
process leaves at once. Our own objects are already destroyed and the data is
on disk at that point.

### 5. JDK 25 is the default Java

Qt 6.11's Gradle wants JDK 21. The script sets `JAVA_HOME` to the JDK 21
folder itself. To use another one: `set IRONLOG_JAVA_HOME=…`.

### 6. Messages you can ignore

- `CMake Deprecation Warning … android.toolchain.cmake` — from the NDK.
- `Qt6QmlAssetDownloaderPrivate could not be found` and `Qt policy QTP0002 is
  not set` — from Qt.
- `Warning: SDK processing. This version only understands SDK XML versions up
  to 3` — from Gradle.
- `Not in debug mode! It is not allowed to use extra arguments` — a release
  APK takes no command-line options (`--demo`, `--data`… are desktop only).

---

## 5. Not done yet

- **Some symbols are empty boxes on Android.** `✕` (Close on sheets and
  screens) and `✎` (edit the reward) are not in Android's fonts. They need
  another character or a drawn icon. `✓`, `›`, `◯` and `▶` are fine.
- **Exercise clips don't play.** The Android kit on this PC has no Qt
  Multimedia, so the app shows the still pictures (as on a desktop without
  it). The clip files are still packed into the APK (about 8 MB).
- **The APK is bigger than it must be** (45 MB). About 17 MB are pictures and
  clips. It also carries all Qt Quick Controls styles; we use only Basic.
- **Tested on the emulator only** (Android 16, x86_64). The arm64 APK was
  built, signed and checked, but not yet run on a real phone.
- **No release key yet.** Make one once, outside the repo, before the first
  public APK.
- **CI does not build the APK yet.**

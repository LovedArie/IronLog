@echo off
rem build-android.bat - build the IronLog APK (Release).   See docs\ANDROID.md.
rem
rem   tools\build-android.bat              arm64-v8a (real phones) -> build-android\
rem   tools\build-android.bat x86_64       for the emulator        -> build-android-x86_64\
rem
rem Signing. Set these three and the APK is signed with YOUR key:
rem   IRONLOG_KEYSTORE        path of the keystore file (never put it in git)
rem   IRONLOG_KEYSTORE_PASS   its password
rem   IRONLOG_KEY_ALIAS       name of the key inside it
rem   IRONLOG_KEY_PASS        (optional) the key's own password, if different
rem Not set: the APK is signed with Android's DEBUG key. Fine for your own
rem phone and the emulator. NOT for a release.
rem
rem Where the tools are. Set a variable before the call to override it:
rem   QT_ROOT            default C:\Qt\6.11.1
rem   ANDROID_SDK_ROOT   default %LOCALAPPDATA%\Android\Sdk
rem   ANDROID_NDK_ROOT   default %ANDROID_SDK_ROOT%\ndk\27.2.12479018
rem   JAVA_HOME          default the JDK 21 from Eclipse Adoptium
rem   ANDROID_OPENSSL_DIR  default %ANDROID_SDK_ROOT%\android_openssl
setlocal EnableExtensions

set "ABI=%~1"
if "%ABI%"=="" set "ABI=arm64-v8a"
if /i "%ABI%"=="arm64-v8a" (
    set "KIT=android_arm64_v8a"
    set "BUILD_NAME=build-android"
) else if /i "%ABI%"=="x86_64" (
    set "KIT=android_x86_64"
    set "BUILD_NAME=build-android-x86_64"
) else (
    echo ERROR: unknown ABI "%ABI%". Use arm64-v8a or x86_64.
    exit /b 1
)

rem The repo root is one folder above this script.
for %%I in ("%~dp0..") do set "ROOT=%%~fI"
set "BUILD=%ROOT%\%BUILD_NAME%"

if not defined QT_ROOT set "QT_ROOT=C:\Qt\6.11.1"
if not defined ANDROID_SDK_ROOT set "ANDROID_SDK_ROOT=%LOCALAPPDATA%\Android\Sdk"
if not defined ANDROID_NDK_ROOT set "ANDROID_NDK_ROOT=%ANDROID_SDK_ROOT%\ndk\27.2.12479018"
if not defined ANDROID_OPENSSL_DIR set "ANDROID_OPENSSL_DIR=%ANDROID_SDK_ROOT%\android_openssl"
rem Qt 6.11 wants JDK 21. A newer default JDK (25) breaks Gradle, so we pick 21
rem ourselves unless IRONLOG_JAVA_HOME says otherwise.
if defined IRONLOG_JAVA_HOME (
    set "JAVA_HOME=%IRONLOG_JAVA_HOME%"
) else (
    for /d %%J in ("%LOCALAPPDATA%\Programs\Eclipse Adoptium\jdk-21*") do set "JAVA_HOME=%%~fJ"
)

set "QT_HOST=%QT_ROOT%\mingw_64"
set "QT_CMAKE=%QT_ROOT%\%KIT%\bin\qt-cmake.bat"

if not exist "%QT_CMAKE%" echo ERROR: no Qt Android kit at "%QT_ROOT%\%KIT%". Add it with the Qt Maintenance Tool. & exit /b 1
if not exist "%QT_HOST%\bin\qmake.exe" echo ERROR: no Qt host kit at "%QT_HOST%". & exit /b 1
if not exist "%ANDROID_SDK_ROOT%\platform-tools" echo ERROR: no Android SDK at "%ANDROID_SDK_ROOT%". & exit /b 1
if not exist "%ANDROID_NDK_ROOT%\build\cmake\android.toolchain.cmake" echo ERROR: no Android NDK at "%ANDROID_NDK_ROOT%". & exit /b 1
if not defined JAVA_HOME echo ERROR: JDK 21 not found. Set IRONLOG_JAVA_HOME. & exit /b 1
if not exist "%JAVA_HOME%\bin\java.exe" echo ERROR: no JDK at "%JAVA_HOME%". & exit /b 1
where ninja >nul 2>nul
if errorlevel 1 echo ERROR: ninja is not on the PATH. & exit /b 1

set "PATH=%JAVA_HOME%\bin;%PATH%"

rem ---- which key signs the APK ----
set "SIGNED_WITH=release"
if not defined IRONLOG_KEYSTORE set "SIGNED_WITH=debug"
if not defined IRONLOG_KEYSTORE_PASS set "SIGNED_WITH=debug"
if not defined IRONLOG_KEY_ALIAS set "SIGNED_WITH=debug"

if "%SIGNED_WITH%"=="release" goto :release_key
rem Android's own debug key. Android Studio / Gradle made it; we never make one.
set "QT_ANDROID_KEYSTORE_PATH=%USERPROFILE%\.android\debug.keystore"
set "QT_ANDROID_KEYSTORE_ALIAS=androiddebugkey"
set "QT_ANDROID_KEYSTORE_STORE_PASS=android"
set "QT_ANDROID_KEYSTORE_KEY_PASS=android"
if not exist "%QT_ANDROID_KEYSTORE_PATH%" (
    echo ERROR: no Android debug keystore at "%QT_ANDROID_KEYSTORE_PATH%".
    echo Build any Android project once in Android Studio or Qt Creator ^(a debug build makes it^),
    echo or set IRONLOG_KEYSTORE, IRONLOG_KEYSTORE_PASS and IRONLOG_KEY_ALIAS.
    exit /b 1
)
goto :key_done
:release_key
if not exist "%IRONLOG_KEYSTORE%" echo ERROR: IRONLOG_KEYSTORE points to "%IRONLOG_KEYSTORE%", which does not exist. & exit /b 1
rem androiddeployqt reads these four itself, so the password is never on a command line.
set "QT_ANDROID_KEYSTORE_PATH=%IRONLOG_KEYSTORE%"
set "QT_ANDROID_KEYSTORE_ALIAS=%IRONLOG_KEY_ALIAS%"
set "QT_ANDROID_KEYSTORE_STORE_PASS=%IRONLOG_KEYSTORE_PASS%"
set "QT_ANDROID_KEYSTORE_KEY_PASS=%IRONLOG_KEYSTORE_PASS%"
if defined IRONLOG_KEY_PASS set "QT_ANDROID_KEYSTORE_KEY_PASS=%IRONLOG_KEY_PASS%"
:key_done

echo.
echo === IronLog for Android: %ABI%, Release, %SIGNED_WITH% key ===
echo Qt    %QT_ROOT%\%KIT%
echo SDK   %ANDROID_SDK_ROOT%
echo NDK   %ANDROID_NDK_ROOT%
echo JDK   %JAVA_HOME%
echo Out   %BUILD%
echo.

call "%QT_CMAKE%" -S "%ROOT%" -B "%BUILD%" -G Ninja ^
    -DCMAKE_BUILD_TYPE=Release ^
    "-DQT_HOST_PATH=%QT_HOST%" ^
    "-DANDROID_SDK_ROOT=%ANDROID_SDK_ROOT%" ^
    "-DANDROID_NDK_ROOT=%ANDROID_NDK_ROOT%" ^
    "-DANDROID_OPENSSL_DIR=%ANDROID_OPENSSL_DIR%" ^
    -DQT_ANDROID_SIGN_APK=ON
if errorlevel 1 echo ERROR: configure failed. & exit /b 1

rem The APK is packaged and signed again on EVERY run. When no source changed,
rem the build would otherwise skip that step and leave the APK of the last run,
rem signed with whatever key that run used (a debug APK under a release name).
set "MADE=%BUILD%\android-build\build\outputs\apk\release\android-build-release-signed.apk"
if exist "%MADE%" del /q "%MADE%"
if exist "%BUILD%\android-build\IronLog.apk" del /q "%BUILD%\android-build\IronLog.apk"

cmake --build "%BUILD%" --target apk
if errorlevel 1 echo ERROR: build failed. & exit /b 1
if not exist "%MADE%" echo ERROR: the build finished but "%MADE%" is missing. & exit /b 1

rem ---- a release APK must not carry the debug key ----
if not "%SIGNED_WITH%"=="release" goto :cert_done
set "APKSIGNER="
for /f "delims=" %%S in ('dir /b /s "%ANDROID_SDK_ROOT%\build-tools\apksigner.bat" 2^>nul') do set "APKSIGNER=%%S"
if not defined APKSIGNER echo ERROR: can't find apksigner in the SDK to check the signature. & exit /b 1
call "%APKSIGNER%" verify --print-certs "%MADE%" > "%BUILD%\apk-cert.txt" 2>&1
if errorlevel 1 type "%BUILD%\apk-cert.txt" & echo ERROR: the APK's signature does not verify. & exit /b 1
findstr /c:"CN=Android Debug" "%BUILD%\apk-cert.txt" >nul
if not errorlevel 1 echo ERROR: the APK is signed with the DEBUG key, not yours. Not copied. & exit /b 1
findstr /c:"Signer #1 certificate DN" "%BUILD%\apk-cert.txt"
:cert_done

rem ---- copy the APK to a name that says what it is ----
set "VERSION=unknown"
for /f "tokens=2 delims==" %%V in ('findstr /b /c:"CMAKE_PROJECT_VERSION:STATIC=" "%BUILD%\CMakeCache.txt"') do set "VERSION=%%V"
set "MADE=%BUILD%\android-build\build\outputs\apk\release\android-build-release-signed.apk"
if not exist "%MADE%" echo ERROR: the build finished but "%MADE%" is missing. & exit /b 1
set "APK=%BUILD%\IronLog-%VERSION%-%ABI%.apk"
if "%SIGNED_WITH%"=="debug" set "APK=%BUILD%\IronLog-%VERSION%-%ABI%-DEBUGKEY.apk"
copy /y "%MADE%" "%APK%" >nul
if errorlevel 1 echo ERROR: can't copy the APK to "%APK%". & exit /b 1

echo.
echo APK: %APK%
if "%SIGNED_WITH%"=="release" (
    echo Signed with the key "%IRONLOG_KEY_ALIAS%" from %IRONLOG_KEYSTORE%.
) else (
    echo.
    echo ************************************************************************
    echo *  WARNING: this APK is signed with the Android DEBUG key.              *
    echo *  It is fine for your own phone and the emulator.                     *
    echo *  DO NOT RELEASE IT. A release needs IRONLOG_KEYSTORE,                *
    echo *  IRONLOG_KEYSTORE_PASS and IRONLOG_KEY_ALIAS. See docs\ANDROID.md.   *
    echo ************************************************************************
)
echo Install: adb install -r "%APK%"
endlocal
exit /b 0

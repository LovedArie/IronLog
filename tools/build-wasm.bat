@echo off
rem build-wasm.bat - build the web app (Qt for WebAssembly) into build-wasm\serve\.
rem
rem     tools\build-wasm.bat            build (Release)
rem     tools\build-wasm.bat clean      delete build-wasm\ first
rem
rem Needs: Qt 6.11.1 with the "WebAssembly (single-threaded)" kit, the desktop
rem MinGW kit (its tools - moc, rcc, qmlcachegen - run on this PC), emsdk with
rem Emscripten 4.0.7 (the ONE version Qt 6.11 is built with), CMake and Ninja.
rem Other folders: set QT_WASM, QT_HOST or EMSDK_DIR before calling.
rem More: docs\WEB.md
setlocal

if not defined QT_WASM   set "QT_WASM=C:\Qt\6.11.1\wasm_singlethread"
if not defined QT_HOST   set "QT_HOST=C:\Qt\6.11.1\mingw_64"
if not defined EMSDK_DIR set "EMSDK_DIR=C:\emsdk"

for %%I in ("%~dp0..") do set "ROOT=%%~fI"
set "BIN=%ROOT%\build-wasm"

if not exist "%QT_WASM%\bin\qt-cmake.bat" echo ERROR: no Qt WebAssembly kit at %QT_WASM% & exit /b 1
if not exist "%QT_HOST%\bin\moc.exe" if not exist "%QT_HOST%\libexec\moc.exe" echo ERROR: no desktop Qt kit at %QT_HOST% & exit /b 1
if not exist "%EMSDK_DIR%\emsdk_env.bat" echo ERROR: no emsdk at %EMSDK_DIR% & exit /b 1
where ninja >nul 2>nul || (echo ERROR: ninja is not on PATH & exit /b 1)

if /i "%~1"=="clean" if exist "%BIN%" rmdir /s /q "%BIN%"

rem Puts emcc on PATH and sets EMSDK, which Qt's toolchain file reads.
call "%EMSDK_DIR%\emsdk_env.bat" >nul 2>nul
where emcc >nul 2>nul || (echo ERROR: emcc not found. Run: %EMSDK_DIR%\emsdk install 4.0.7 ^&^& %EMSDK_DIR%\emsdk activate 4.0.7 & exit /b 1)

rem No tests here: they are desktop programs. Only the app target is built.
call "%QT_WASM%\bin\qt-cmake.bat" -S "%ROOT%" -B "%BIN%" -G Ninja ^
    -DQT_HOST_PATH="%QT_HOST:\=/%" -DCMAKE_BUILD_TYPE=Release -DIRONLOG_BUILD_TESTS=OFF
if errorlevel 1 exit /b 1

cmake --build "%BIN%" --target IronLog
if errorlevel 1 exit /b 1

cmake -DSRC="%ROOT:\=/%" -DBIN="%BIN:\=/%" -P "%ROOT%\tools\assemble-web.cmake"
if errorlevel 1 exit /b 1
endlocal

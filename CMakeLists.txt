# IronLog — a phone-first training coach (C++17 + Qt 6 Quick/QML).
#
# Layers, one target each (folder names match; arrows only point DOWN):
#   ironlog_core      src/core/      pure C++17 domain. NO Qt. Builds anywhere.
#   ironlog_services  src/services/  JSON store, the one controller, sync client.
#                                    Qt Core/Gui/Network.
#   IronLog           src/vm/ + ui-qml/   view models (QML singletons) + QML screens.
#   ironlog-server    server/        the sync server (Qt HTTP Server). Knows NOTHING
#                                    about training: it stores each user's log as
#                                    an opaque blob, so it doesn't link the core.
#   test_core / test_services / test_online   Catch2 tests (catch.hpp in include/).
# Content (exercises, programs, ladders, rules) is JSON in data/, bundled as
# Qt resources under ":/data" (arc42 §8.22).
#
# Sources are found with GLOBs on purpose: adding a .cpp, .qml or .json file
# needs NO edit here (CONFIGURE_DEPENDS re-checks the folders on every build).
#
# The core builds and tests even on a machine without Qt:
#     cmake -S . -B build -DIRONLOG_BUILD_APP=OFF -DIRONLOG_BUILD_SERVER=OFF
# Only the server (on the VPS, from Ubuntu's Qt packages):
#     cmake -S . -B build-server -DIRONLOG_BUILD_APP=OFF -DIRONLOG_BUILD_TESTS=OFF
cmake_minimum_required(VERSION 3.21)

project(IronLog
    VERSION 0.7.0
    DESCRIPTION "Phone-first training coach: plans, guided sessions, progress, an optional game"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Tests and the server are DESKTOP-ONLY (TickTimer lesson). On Android every
# executable becomes its own APK, and a phone has no business running a server.
if(ANDROID OR EMSCRIPTEN)
    set(IRONLOG_DESKTOP OFF)
    set(_bundle_default ON)     # a phone has no source folder to read pictures from
else()
    set(IRONLOG_DESKTOP ON)
    set(_bundle_default OFF)
endif()

option(IRONLOG_BUILD_APP     "Build the Qt Quick application" ON)
option(IRONLOG_BUILD_SERVER  "Build ironlog-server (needs the Qt HTTP Server module)" ON)
option(IRONLOG_BUILD_TESTS   "Build the Catch2 unit tests"    ON)
option(IRONLOG_BUNDLE_ASSETS "Put the exercise pictures inside the executable (phones, releases)" ${_bundle_default})
if(NOT IRONLOG_DESKTOP)
    set(IRONLOG_BUILD_SERVER OFF)
    set(IRONLOG_BUILD_TESTS OFF)
endif()

# Warnings are free bug reports. Turn them on for our own targets only.
function(ironlog_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

# ---------------------------------------------------------------------------
# 1. Domain core — pure C++. Everything the app KNOWS about training.
# ---------------------------------------------------------------------------
file(GLOB CORE_SOURCES CONFIGURE_DEPENDS src/core/*.cpp include/core/*.h)
add_library(ironlog_core STATIC ${CORE_SOURCES})
target_include_directories(ironlog_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
ironlog_warnings(ironlog_core)

# ---------------------------------------------------------------------------
# 2. Services (store, controller, sync client) — needed by the app and its tests
# ---------------------------------------------------------------------------
if(IRONLOG_BUILD_APP OR IRONLOG_BUILD_TESTS OR IRONLOG_BUILD_SERVER)
    # Adding a Qt module is ALWAYS two edits: this COMPONENTS list AND a
    # target_link_libraries line below. (TickTimer lesson — TROUBLESHOOTING.)
    # 6.4 is enough for the services and the server (Ubuntu 24.04's apt Qt);
    # the QML app asks for 6.5 below.
    find_package(Qt6 6.4 QUIET COMPONENTS Core Gui Network)
endif()
if(IRONLOG_BUILD_APP AND NOT Qt6_FOUND)
    message(FATAL_ERROR "The app needs Qt 6.5+ (Core, Gui, Network, Qml, Quick). "
                        "Configure with -DIRONLOG_BUILD_APP=OFF to build only the core.")
endif()
if(Qt6_FOUND)
    if(IRONLOG_BUILD_APP)
        qt_standard_project_setup(REQUIRES 6.5)
    else()
        qt_standard_project_setup()
    endif()
endif()

if(Qt6_FOUND AND (IRONLOG_BUILD_APP OR IRONLOG_BUILD_TESTS))
    # Services: store, JSON, the controller every write goes through, sync.
    # No QML here, so test_services runs without a window.
    file(GLOB SERVICES_SOURCES CONFIGURE_DEPENDS src/services/*.cpp include/services/*.h)
    add_library(ironlog_services STATIC ${SERVICES_SOURCES})
    target_link_libraries(ironlog_services PUBLIC ironlog_core Qt6::Core Qt6::Gui Qt6::Network)
    target_compile_definitions(ironlog_services PUBLIC IRONLOG_VERSION="${PROJECT_VERSION}")
    ironlog_warnings(ironlog_services)
endif()

# ---------------------------------------------------------------------------
# 3. The application (Qt Quick)
# ---------------------------------------------------------------------------
if(IRONLOG_BUILD_APP)
    find_package(Qt6 6.5 REQUIRED COMPONENTS Qml Quick QuickControls2)
    find_package(Qt6 QUIET COMPONENTS Multimedia)   # optional: exercise clips

    # Training content → ":/data/…"
    file(GLOB_RECURSE DATA_FILES CONFIGURE_DEPENDS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} data/*.json)
    list(APPEND DATA_FILES data/common-passwords.txt)   # leaked-password check (arc42 §8.8)
    # The picture index and the body-map outlines are small; always bundled.
    set(SMALL_ASSETS assets/exercises/exercises.json assets/game/bodymap-paths.json assets/game/ironlog-bodymap-key.png)

    # The app: view models (C++ QML singletons) + QML files.
    file(GLOB VM_SOURCES CONFIGURE_DEPENDS src/vm/*.cpp include/vm/*.h)
    file(GLOB_RECURSE QML_FILES CONFIGURE_DEPENDS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} ui-qml/*.qml)
    foreach(f ${QML_FILES})
        # Flatten: every QML file lands in ONE folder of the module, so files
        # see each other without imports. File names must be unique.
        get_filename_component(base ${f} NAME)
        set_source_files_properties(${f} PROPERTIES QT_RESOURCE_ALIAS ${base})
        if(f MATCHES "^ui-qml/singletons/")
            set_source_files_properties(${f} PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
        endif()
    endforeach()

    qt_add_executable(IronLog src/app/main.cpp)
    # OUTPUT_DIRECTORY: by default the module's build folder is named after
    # its URI, "IronLog/" — the same name as the Linux executable, so the
    # linker fails with "cannot open output file IronLog: Is a directory".
    # Windows (IronLog.exe) and Android (libIronLog.so) never noticed.
    qt_add_qml_module(IronLog
        URI IronLog
        VERSION 1.0
        OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/qml/IronLog
        QML_FILES ${QML_FILES}
        SOURCES ${VM_SOURCES}
    )
    qt_add_resources(IronLog "content" PREFIX "/" FILES ${DATA_FILES} ${SMALL_ASSETS})

    # qmltyperegistrar includes view-model headers by bare file name.
    target_include_directories(IronLog PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include/vm)
    target_link_libraries(IronLog PRIVATE ironlog_services Qt6::Qml Qt6::Quick Qt6::QuickControls2)
    # The server the sign-in screens offer, so nobody has to type it. Set it
    # once for your builds: -DIRONLOG_DEFAULT_SERVER=ironlog.yourdomain.com
    set(IRONLOG_DEFAULT_SERVER "" CACHE STRING "Server address pre-filled on Sign in / Join")
    target_compile_definitions(IronLog PRIVATE
        IRONLOG_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
        IRONLOG_DEFAULT_SERVER="${IRONLOG_DEFAULT_SERVER}")
    if(Qt6Multimedia_FOUND)
        target_link_libraries(IronLog PRIVATE Qt6::Multimedia)
        target_compile_definitions(IronLog PRIVATE IRONLOG_HAS_MULTIMEDIA)
    endif()
    if(IRONLOG_BUNDLE_ASSETS)
        file(GLOB PICTURES CONFIGURE_DEPENDS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}
             assets/exercises/*.jpg assets/exercises/clips/*.mp4)
        qt_add_resources(IronLog "pictures" PREFIX "/" BIG_RESOURCES FILES ${PICTURES})
        target_compile_definitions(IronLog PRIVATE IRONLOG_BUNDLED_ASSETS)
    endif()
    ironlog_warnings(IronLog)

    # WIN32_EXECUTABLE: no extra black console window behind the app on
    # Windows. MACOSX_BUNDLE: a proper .app on macOS.
    set_target_properties(IronLog PROPERTIES WIN32_EXECUTABLE ON MACOSX_BUNDLE ON)

    # ---- Android packaging (docs/ANDROID.md) --------------------------------
    # qt_add_executable builds the app as a shared library on an Android kit;
    # androiddeployqt wraps it in a Gradle project and makes the APK. These
    # properties are the facts stamped into the package.
    if(ANDROID)
        # versionCode: Android's "is this an upgrade?" number. It must only go
        # up, so it is DERIVED from project(VERSION) — never typed (TickTimer
        # had a hand-typed one 16 versions stale). 0.7.0 → 700, 1.2.3 → 10203.
        math(EXPR _version_code
             "${PROJECT_VERSION_MAJOR} * 10000 + ${PROJECT_VERSION_MINOR} * 100 + ${PROJECT_VERSION_PATCH}")
        set_target_properties(IronLog PROPERTIES
            # Android tells apps apart by this id. A build with a DIFFERENT id
            # installs as a second app with an empty log. Picked once; keep it.
            QT_ANDROID_PACKAGE_NAME       "io.github.lovedarie.ironlog"
            QT_ANDROID_VERSION_CODE       ${_version_code}
            QT_ANDROID_VERSION_NAME       "${PROJECT_VERSION}"
            # Android 9 and newer.
            QT_ANDROID_MIN_SDK_VERSION    "28"
            # 35+ forces edge-to-edge: the app would draw under the status and
            # gesture bars and must inset itself. Our screens assume an inset
            # window, so stay at 34 until someone adds safe-area handling and
            # tests it on a phone (TickTimer v30.7, same reason).
            QT_ANDROID_TARGET_SDK_VERSION "34"
        )

        # ---- OpenSSL, which Qt for Android does NOT ship -------------------
        # Qt packages its TLS *plugin* but not the OpenSSL libraries the
        # plugin calls. Without them the APK installs and runs, and every
        # https:// request fails as "Can't reach the server" — a network
        # error's clothes on a packaging bug. It cost TickTimer an evening,
        # so here it is a configure ERROR, not a surprise on the phone.
        set(IRONLOG_ANDROID_OPENSSL "" CACHE PATH
            "Path to a KDAB/android_openssl checkout (has android_openssl.cmake)")
        if(NOT IRONLOG_ANDROID_OPENSSL)
            foreach(_guess
                    "$ENV{ANDROID_SDK_ROOT}/android_openssl"
                    "$ENV{ANDROID_HOME}/android_openssl"
                    "$ENV{LOCALAPPDATA}/Android/Sdk/android_openssl"
                    "$ENV{HOME}/Android/Sdk/android_openssl")
                if(EXISTS "${_guess}/android_openssl.cmake")
                    set(IRONLOG_ANDROID_OPENSSL "${_guess}")
                    break()
                endif()
            endforeach()
        endif()
        if(NOT EXISTS "${IRONLOG_ANDROID_OPENSSL}/android_openssl.cmake")
            message(FATAL_ERROR
                "The Android build needs OpenSSL, and it was not found.\n"
                "Without it the APK can't make a single https:// request "
                "and sync fails as 'Can't reach the server'.\n"
                "Fix: Qt Creator → Preferences → Devices → Android → Download "
                "OpenSSL, or `git clone https://github.com/KDAB/android_openssl`, "
                "then configure with -DIRONLOG_ANDROID_OPENSSL=<that folder>.")
        endif()
        include("${IRONLOG_ANDROID_OPENSSL}/android_openssl.cmake")
        add_android_openssl_libraries(IronLog)
        message(STATUS "Android OpenSSL: ${IRONLOG_ANDROID_OPENSSL}")
    endif()
endif()

# ---------------------------------------------------------------------------
# 4. The sync server (desktop/Linux only; needs the Qt HTTP Server module)
#    Runs behind Caddy on 127.0.0.1:8081 (ADR-016, arc42 §7).
# ---------------------------------------------------------------------------
if(IRONLOG_BUILD_SERVER)
    find_package(Qt6 6.4 QUIET COMPONENTS Core Network HttpServer)
    if(Qt6HttpServer_FOUND)
        file(GLOB SERVER_SOURCES CONFIGURE_DEPENDS server/*.cpp server/*.h)
        qt_add_executable(ironlog-server ${SERVER_SOURCES})
        target_link_libraries(ironlog-server PRIVATE Qt6::Core Qt6::Network Qt6::HttpServer)
        target_compile_definitions(ironlog-server PRIVATE IRONLOG_VERSION="${PROJECT_VERSION}")
        # A console program: its banner and errors go to the terminal/journal.
        set_target_properties(ironlog-server PROPERTIES WIN32_EXECUTABLE OFF MACOSX_BUNDLE OFF)
        ironlog_warnings(ironlog-server)
    else()
        message(STATUS "Qt HTTP Server not found: ironlog-server and test_online are skipped. "
                       "Add the 'Qt HTTP Server' module in the Qt Maintenance Tool "
                       "(Ubuntu: apt install qt6-httpserver-dev) to build them.")
    endif()
endif()

# ---------------------------------------------------------------------------
# 5. Tests — run with:  ctest --test-dir build --output-on-failure
#    tests/core/*.cpp     → test_core      (no Qt)
#    tests/services/*.cpp → test_services  (Qt Core/Gui, no window)
#    tests/online/*.cpp   → test_online    (starts the REAL ironlog-server
#                                           and syncs two "devices" through it)
# ---------------------------------------------------------------------------
if(IRONLOG_BUILD_TESTS)
    enable_testing()

    # Catch2's main() compiled once, shared by every test executable.
    add_library(catch_main OBJECT tests/test_main.cpp)
    target_include_directories(catch_main PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

    file(GLOB TEST_CORE_SOURCES CONFIGURE_DEPENDS tests/core/*.cpp)
    add_executable(test_core ${TEST_CORE_SOURCES} $<TARGET_OBJECTS:catch_main>)
    target_link_libraries(test_core PRIVATE ironlog_core)
    add_test(NAME core COMMAND test_core)

    if(TARGET ironlog_services)
        file(GLOB TEST_SERVICES_SOURCES CONFIGURE_DEPENDS tests/services/*.cpp)
        add_executable(test_services ${TEST_SERVICES_SOURCES} $<TARGET_OBJECTS:catch_main>)
        target_link_libraries(test_services PRIVATE ironlog_services)
        target_compile_definitions(test_services PRIVATE IRONLOG_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
        add_test(NAME services COMMAND test_services)
    endif()

    if(TARGET ironlog_services AND TARGET ironlog-server)
        file(GLOB TEST_ONLINE_SOURCES CONFIGURE_DEPENDS tests/online/*.cpp)
        add_executable(test_online ${TEST_ONLINE_SOURCES} $<TARGET_OBJECTS:catch_main>)
        target_link_libraries(test_online PRIVATE ironlog_services)
        # The test starts the server binary itself, so it must know where it is.
        target_compile_definitions(test_online PRIVATE
            IRONLOG_SERVER_EXE="$<TARGET_FILE:ironlog-server>"
            IRONLOG_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
        add_dependencies(test_online ironlog-server)
        add_test(NAME online COMMAND test_online)
    endif()
endif()

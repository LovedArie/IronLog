# IronLog — a phone-first training coach (C++17 + Qt 6 Quick/QML).
#
# Layers, one target each (folder names match; arrows only point DOWN):
#   ironlog_core      src/core/      pure C++17 domain. NO Qt. Builds anywhere.
#   ironlog_services  src/services/  JSON store + the one controller. Qt Core/Gui.
#   IronLog           src/vm/ + ui-qml/   view models (QML singletons) + QML screens.
#   test_core / test_services        Catch2 tests (catch.hpp ships in include/).
# Content (exercises, programs, ladders, rules) is JSON in data/, bundled as
# Qt resources under ":/data" (arc42 §8.22).
#
# Sources are found with GLOBs on purpose: adding a .cpp, .qml or .json file
# needs NO edit here (CONFIGURE_DEPENDS re-checks the folders on every build).
#
# The core builds and tests even on a machine without Qt:
#     cmake -S . -B build -DIRONLOG_BUILD_APP=OFF
cmake_minimum_required(VERSION 3.21)

project(IronLog
    VERSION 0.7.3
    DESCRIPTION "Phone-first training coach: plans, guided sessions, progress, an optional game"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(IRONLOG_BUILD_APP     "Build the Qt Quick application" ON)
option(IRONLOG_BUILD_TESTS   "Build the Catch2 unit tests"    ON)
option(IRONLOG_BUILD_SERVER "Build ironlog-server (accounts + sync; Qt Core/Network only)" ON)
option(IRONLOG_BUNDLE_ASSETS "Put the exercise pictures inside the executable (phones, releases)" OFF)

# ---- Android, part 1 of 2 (docs/ANDROID.md) ----
if(ANDROID)
    # A phone has no source tree: the pictures must be inside the APK.
    set(IRONLOG_BUNDLE_ASSETS ON)
    # The tests are desktop programs; they can't run from an APK.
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
# 2. Services + application
# ---------------------------------------------------------------------------
if(IRONLOG_BUILD_APP)
    # Adding a Qt module is ALWAYS two edits: this COMPONENTS list AND a
    # target_link_libraries line below. (TickTimer lesson — TROUBLESHOOTING.)
    find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Network Qml Quick QuickControls2)
    find_package(Qt6 QUIET COMPONENTS Multimedia)   # optional: exercise clips
    find_package(Qt6 REQUIRED COMPONENTS Network)   # HTTPS for sync
    qt_standard_project_setup(REQUIRES 6.5)

    # Services: store, JSON, the controller every write goes through.
    # No QML here, so test_services runs without a window.
    file(GLOB SERVICES_SOURCES CONFIGURE_DEPENDS src/services/*.cpp include/services/*.h)
    add_library(ironlog_services STATIC ${SERVICES_SOURCES})
    target_link_libraries(ironlog_services PUBLIC ironlog_core Qt6::Core Qt6::Gui Qt6::Network)
    ironlog_warnings(ironlog_services)

    # Training content → ":/data/…"
    file(GLOB_RECURSE DATA_FILES CONFIGURE_DEPENDS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} data/*.json data/*.txt)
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
    qt_add_qml_module(IronLog
        URI IronLog
        VERSION 1.0
        # Not the default <build>/IronLog/: on Linux that folder has the very
        # name of the executable, and the link step fails ("Is a directory").
        OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/qml/IronLog
        QML_FILES ${QML_FILES}
        SOURCES ${VM_SOURCES}
    )
    qt_add_resources(IronLog "content" PREFIX "/" FILES ${DATA_FILES} ${SMALL_ASSETS})

    # qmltyperegistrar includes view-model headers by bare file name.
    target_include_directories(IronLog PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include/vm)
    target_link_libraries(IronLog PRIVATE ironlog_services Qt6::Qml Qt6::Quick Qt6::QuickControls2)
    target_compile_definitions(IronLog PRIVATE
        IRONLOG_VERSION="${PROJECT_VERSION}"
        IRONLOG_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    # The server address the sign-in screen starts with, e.g.
    #   -DIRONLOG_DEFAULT_SERVER=https://ironlog.example.com
    set(IRONLOG_DEFAULT_SERVER "" CACHE STRING "Server address pre-filled on the sign-in screen")
    if(IRONLOG_DEFAULT_SERVER)
        target_compile_definitions(IronLog PRIVATE IRONLOG_DEFAULT_SERVER="${IRONLOG_DEFAULT_SERVER}")
    endif()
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
    target_link_libraries(IronLog PRIVATE Qt6::Network)

    # ---- Android, part 2 of 2 (docs/ANDROID.md) ----
    if(ANDROID)
        # The APK's version comes from project(VERSION) above. Never type it
        # in android/AndroidManifest.xml. 0.6.0 -> name "0.6.0", code 600.
        math(EXPR IRONLOG_VERSION_CODE
             "${PROJECT_VERSION_MAJOR} * 10000 + ${PROJECT_VERSION_MINOR} * 100 + ${PROJECT_VERSION_PATCH}")
        set_target_properties(IronLog PROPERTIES
            QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
            QT_ANDROID_PACKAGE_NAME       "org.ironlog.app"
            QT_ANDROID_VERSION_NAME       "${PROJECT_VERSION}"
            QT_ANDROID_VERSION_CODE       "${IRONLOG_VERSION_CODE}"
        )

        # HTTPS needs OpenSSL, and Android has none an app may use. We ship
        # KDAB's android_openssl (libssl_3.so + libcrypto_3.so) in the APK.
        # No OpenSSL = an app that builds fine and then can't sync. So: stop here.
        if(NOT ANDROID_OPENSSL_DIR)
            if(ANDROID_SDK_ROOT)
                set(ANDROID_OPENSSL_DIR "${ANDROID_SDK_ROOT}/android_openssl")
            elseif(DEFINED ENV{ANDROID_SDK_ROOT})
                set(ANDROID_OPENSSL_DIR "$ENV{ANDROID_SDK_ROOT}/android_openssl")
            endif()
        endif()
        if(NOT ANDROID_OPENSSL_DIR OR NOT EXISTS "${ANDROID_OPENSSL_DIR}/android_openssl.cmake")
            message(FATAL_ERROR
                "IronLog: OpenSSL for Android was not found (looked in '${ANDROID_OPENSSL_DIR}').\n"
                "Get it: git clone https://github.com/KDAB/android_openssl <Android SDK>/android_openssl\n"
                "(or Qt Creator: Preferences > Devices > Android > Android OpenSSL settings).\n"
                "Then pass -DANDROID_OPENSSL_DIR=<that folder>, or set ANDROID_SDK_ROOT.")
        endif()
        include("${ANDROID_OPENSSL_DIR}/android_openssl.cmake")
        add_android_openssl_libraries(IronLog)
    endif()
endif()

# ---------------------------------------------------------------------------
# 2b. Web build (Qt for WebAssembly) — the iPhone's way in. docs/WEB.md.
#     Built by tools/build-wasm.bat; nothing here touches other platforms.
# ---------------------------------------------------------------------------
if(EMSCRIPTEN AND IRONLOG_BUILD_APP)
    # Network: pictures are fetched by URL, and the sync client needs it.
    find_package(Qt6 REQUIRED COMPONENTS Network)
    target_link_libraries(IronLog PRIVATE Qt6::Network)

    # Saved data: web/index.html mounts IndexedDB (IDBFS) on /ironlog. The
    # page needs the IDBFS object, so link it and export it (Persist.h).
    target_link_options(IronLog PRIVATE -lidbfs.js)
    set_target_properties(IronLog PROPERTIES QT_WASM_EXTRA_EXPORTED_METHODS "IDBFS")

    # Pictures stay OUT of the .wasm: plain files next to index.html, loaded
    # one by one when a screen shows them. The app only gets the name list.
    if(NOT IRONLOG_BUNDLE_ASSETS)
        file(GLOB WEB_PICTURES CONFIGURE_DEPENDS RELATIVE ${CMAKE_CURRENT_SOURCE_DIR}/assets/exercises
             assets/exercises/*.jpg)
        list(JOIN WEB_PICTURES "\n" WEB_PICTURE_LIST)
        file(CONFIGURE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/web-pictures.txt CONTENT "${WEB_PICTURE_LIST}\n" @ONLY)
        set_source_files_properties(${CMAKE_CURRENT_BINARY_DIR}/web-pictures.txt
            PROPERTIES QT_RESOURCE_ALIAS assets/exercises/pictures.txt)
        qt_add_resources(IronLog "webpictures" PREFIX "/" FILES ${CMAKE_CURRENT_BINARY_DIR}/web-pictures.txt)
    endif()
endif()

# ---------------------------------------------------------------------------
# 3. The sync server — a separate program for the box (arc42 §7.1).
#    Needs only Qt Core + Network, so the server machine needs no graphics:
#        cmake -S . -B build-server -DIRONLOG_BUILD_APP=OFF -DIRONLOG_BUILD_TESTS=OFF
#    (Ubuntu: apt install qt6-base-dev). Not built for phones or the web.
# ---------------------------------------------------------------------------
if(IRONLOG_BUILD_SERVER AND NOT ANDROID AND NOT EMSCRIPTEN AND NOT IOS)
    find_package(Qt6 6.4 QUIET COMPONENTS Core Network)
    if(Qt6Network_FOUND)
        set(CMAKE_AUTOMOC ON)
        file(GLOB SERVER_SOURCES CONFIGURE_DEPENDS server/*.cpp server/*.h)
        add_executable(ironlog-server ${SERVER_SOURCES})
        target_include_directories(ironlog-server PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
        target_link_libraries(ironlog-server PRIVATE Qt6::Core Qt6::Network)
        target_compile_definitions(ironlog-server PRIVATE IRONLOG_VERSION="${PROJECT_VERSION}")
        ironlog_warnings(ironlog-server)
    else()
        message(STATUS "Qt Core/Network not found: ironlog-server is not built")
    endif()
endif()

# ---------------------------------------------------------------------------
# 4. Tests — run with:  ctest --test-dir build --output-on-failure
#    tests/core/*.cpp     → test_core      (no Qt)
#    tests/services/*.cpp → test_services  (Qt Core/Gui, no window)
#    tests/sync/*.cpp     → test_sync_live (needs ironlog-server; starts it itself)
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

    if(IRONLOG_BUILD_APP)
        file(GLOB TEST_SERVICES_SOURCES CONFIGURE_DEPENDS tests/services/*.cpp)
        add_executable(test_services ${TEST_SERVICES_SOURCES} $<TARGET_OBJECTS:catch_main>)
        target_link_libraries(test_services PRIVATE ironlog_services)
        target_compile_definitions(test_services PRIVATE IRONLOG_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
        add_test(NAME services COMMAND test_services)

        # tests/sync/*.cpp → test_sync_live: the sync client against a real
        # ironlog-server process on a free loopback port.
        if(TARGET ironlog-server)
            file(GLOB TEST_SYNC_SOURCES CONFIGURE_DEPENDS tests/sync/*.cpp)
            add_executable(test_sync_live ${TEST_SYNC_SOURCES})
            target_include_directories(test_sync_live PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
            target_link_libraries(test_sync_live PRIVATE ironlog_services)
            target_compile_definitions(test_sync_live PRIVATE
                IRONLOG_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
                IRONLOG_VERSION="${PROJECT_VERSION}"
                IRONLOG_SERVER_EXE="$<TARGET_FILE:ironlog-server>")
            if(MINGW)   # Catch2 + Qt in a debug build: more sections than a normal .obj allows
                target_compile_options(test_sync_live PRIVATE -Wa,-mbig-obj)
            endif()
            add_dependencies(test_sync_live ironlog-server)
            add_test(NAME sync_live COMMAND test_sync_live)
        endif()
    endif()
endif()

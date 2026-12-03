# assemble-web.cmake — make the ready-to-serve folder for the web app.
# Called by tools/build-wasm.bat after the build:
#
#     cmake -DSRC=<repo> -DBIN=<repo>/build-wasm -P tools/assemble-web.cmake
#
# Result: <BIN>/serve/ with index.html, IronLog.js, IronLog.wasm, qtloader.js,
# manifest.webmanifest, icons/ and assets/exercises/*.jpg. Copy that folder
# to the server as it is (docs/WEB.md).

if(NOT SRC OR NOT BIN)
    message(FATAL_ERROR "Usage: cmake -DSRC=<repo> -DBIN=<build folder> -P assemble-web.cmake")
endif()
set(OUT "${BIN}/serve")

foreach(f IronLog.js IronLog.wasm qtloader.js)
    if(NOT EXISTS "${BIN}/${f}")
        message(FATAL_ERROR "${BIN}/${f} is missing. Did the build finish?")
    endif()
endforeach()

# Start clean: a file left from an older build must not be served.
file(REMOVE_RECURSE "${OUT}")
file(MAKE_DIRECTORY "${OUT}")
file(COPY "${BIN}/IronLog.js" "${BIN}/IronLog.wasm" "${BIN}/qtloader.js" DESTINATION "${OUT}")
file(COPY "${SRC}/web/manifest.webmanifest" "${SRC}/web/icons" DESTINATION "${OUT}")

# The version comes from project(VERSION) through the build's cache.
file(STRINGS "${BIN}/CMakeCache.txt" version_line REGEX "^CMAKE_PROJECT_VERSION:")
string(REGEX REPLACE "^[^=]*=" "" VERSION "${version_line}")
file(SIZE "${BIN}/IronLog.wasm" WASM_BYTES)
configure_file("${SRC}/web/index.html" "${OUT}/index.html" @ONLY)

# Pictures are plain files, fetched one at a time (docs/WEB.md "Pictures").
# No clips: the web kit has no Qt Multimedia, so nothing could play them.
file(STRINGS "${BIN}/CMakeCache.txt" bundled REGEX "^IRONLOG_BUNDLE_ASSETS:BOOL=(ON|TRUE|1)$")
if(NOT bundled)
    file(GLOB pictures "${SRC}/assets/exercises/*.jpg")
    file(COPY ${pictures} DESTINATION "${OUT}/assets/exercises")
    list(LENGTH pictures picture_count)
else()
    set(picture_count "0 (they are inside the .wasm)")
endif()

math(EXPR wasm_mb10 "${WASM_BYTES} * 10 / 1048576")
string(REGEX REPLACE "(.)$" ".\\1" wasm_mb "${wasm_mb10}")
message(STATUS "IronLog ${VERSION} web app -> ${OUT}")
message(STATUS "  IronLog.wasm: ${WASM_BYTES} bytes (${wasm_mb} MB), pictures: ${picture_count}")
message(STATUS "  Try it:  cd build-wasm/serve  &&  python -m http.server 8099   ->  http://localhost:8099/")

#!/usr/bin/env bash
# Screenshots of the account screens, from the REAL app against a REAL
# server (UI spec page 09). Also a runtime check: any QML warning fails it.
#
#   tools/spec-shots/shoot-account.sh <build-dir> <out-dir>
#
# Needs QT_QPA_PLATFORM=offscreen on a machine without a display (CI).
set -euo pipefail
BUILD="$(cd "$1" && pwd)"; OUT="$2"
HERE="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "$OUT"; OUT="$(cd "$OUT" && pwd)"
WORK="$(mktemp -d)"
APP="$BUILD/IronLog"
SIZE=390x844
DAY=2026-11-23

"$BUILD/ironlog-server" --data "$WORK/server" --port 18081 --invite test-invite > "$WORK/server.log" 2>&1 &
SERVER=$!
trap 'kill $SERVER 2>/dev/null || true; rm -rf "$WORK"' EXIT
sleep 1

shot() {   # shot <name> <data-file> <driver> <delay-ms> [--demo]
    local name=$1 data=$2 driver=$3 delay=$4; shift 4
    "$APP" --data "$WORK/$data" --date $DAY --size $SIZE "$@" \
           --init "$HERE/$driver" --screenshot "$OUT/$name.png" --delay "$delay" 2> "$WORK/$name.log" || {
        echo "FAILED: $name"; cat "$WORK/$name.log"; exit 1; }
    if grep -i -E "qml|spec-shots" "$WORK/$name.log"; then
        echo "QML warnings in $name (above)"; exit 1
    fi
    echo "ok  $name.png"
}

# Signed out (sample data, so first run doesn't open on top)
shot acct-signedout     demo.json  open-account.qml        1200 --demo
shot acct-signin        demo.json  open-signin.qml         1200 --demo
shot acct-signin-error  demo.json  open-signin-error.qml   1200 --demo
shot acct-join          demo.json  open-join.qml           1200 --demo
shot onb-account        fresh.json open-first-run-account.qml 1200

# Device 1 joins (makes the key: ~1–2 s), device 2 signs in to the same account.
shot acct-joined        phone.json join-then-account.qml   9000
shot acct-synced        pc.json    signin-then-account.qml 9000
shot acct-signout-sheet pc.json    open-signout-sheet.qml  1500
shot today-synced       pc.json    open-today.qml          1200

echo "server log:"; cat "$WORK/server.log"

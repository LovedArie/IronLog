#!/bin/sh
# app-backup <app> — one dated tarball of /var/lib/<app> in /var/backups/<app>.
# Installed once per box as /usr/local/bin/app-backup; run nightly by
# app-backup@<app>.timer (docs/rollout/02_new_server.md §F, 03 step 9).
#
# The tarball is written as .partial and renamed when complete, so a file
# named <app>-<date>.tar.gz is always a whole backup.
set -eu

APP="${1:?usage: app-backup <app>}"
SRC="/var/lib/$APP"
DEST="/var/backups/$APP"
KEEP_DAYS=30

[ -d "$SRC" ] || { echo "app-backup: $SRC does not exist" >&2; exit 1; }
mkdir -p "$DEST"
chmod 700 "$DEST"

OUT="$DEST/$APP-$(date +%Y-%m-%d).tar.gz"
tar -czf "$OUT.partial" -C /var/lib "$APP"
mv -f "$OUT.partial" "$OUT"

# Old copies go; today's stays whatever happens.
find "$DEST" -name "$APP-*.tar.gz" -mtime "+$KEEP_DAYS" -delete
echo "app-backup: wrote $OUT ($(du -h "$OUT" | cut -f1))"

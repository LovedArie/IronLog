#!/bin/sh
# IronLog data backup — one dated tarball of /var/lib/ironlog.
# Copied from TickTimer's deploy/ticktimer-backup.sh, which has been
# restored for real (TickTimer ROLLOUT §2g). Same rules:
#
#   * WRITE THEN RENAME: the archive is .partial until `tar -t` has read it
#     back. A backup killed halfway must not look finished.
#   * Same machine only. It protects against a bad write or a wrong rm, not
#     against losing the box: copy the tarballs off it too (ROLLOUT Stage 3).
#   * The backup is also the migration: moving to another box = restore last
#     night's tarball there.
#
# Unlike TickTimer's server, ironlog-server writes EVERY file with QSaveFile
# (server/JsonFile.cpp), so a tarball can't catch a half-written file.
#
# Install:  install -m 755 deploy/ironlog-backup.sh /usr/local/bin/ironlog-backup

set -eu

DATA_DIR="${IRONLOG_DATA:-/var/lib/ironlog}"
DEST_DIR="${IRONLOG_BACKUP_DIR:-/var/backups/ironlog}"
KEEP_DAYS="${IRONLOG_BACKUP_KEEP:-30}"

if [ ! -d "$DATA_DIR" ]; then
    echo "ironlog-backup: no data directory at $DATA_DIR" >&2
    exit 1
fi
mkdir -p "$DEST_DIR"
chmod 700 "$DEST_DIR"       # the logs are personal; root only

STAMP="$(date -u +%Y-%m-%dT%H%M%SZ)"
OUT="$DEST_DIR/ironlog-$STAMP.tar.gz"

tar -czf "$OUT.partial" -C "$(dirname "$DATA_DIR")" "$(basename "$DATA_DIR")"
tar -tzf "$OUT.partial" >/dev/null
mv "$OUT.partial" "$OUT"

if [ ! -s "$DATA_DIR/accounts.json" ]; then
    echo "ironlog-backup: WARNING accounts.json is empty or missing" >&2
fi

find "$DEST_DIR" -name 'ironlog-*.tar.gz' -type f -mtime "+$KEEP_DAYS" -delete
find "$DEST_DIR" -name 'ironlog-*.tar.gz.partial' -type f -mtime +1 -delete

COUNT="$(find "$DEST_DIR" -name 'ironlog-*.tar.gz' -type f | wc -l)"
SIZE="$(du -h "$OUT" | cut -f1)"
echo "ironlog-backup: wrote $OUT ($SIZE); $COUNT kept in $DEST_DIR"

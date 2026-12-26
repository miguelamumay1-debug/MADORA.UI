#!/bin/bash
set -euo pipefail
ROOT="${1:-/roms}"
[ -d "$ROOT/madora" ] || { [ -d /roms2/madora ] && ROOT=/roms2; }
BASE="$ROOT/madora"
CACHE="$BASE/downloaded-update"
ACTION="${2:-download}"
RELEASE="https://github.com/miguelamumay1-debug/MADORA.UI/releases/latest/download"
[ -d "$BASE" ] || exit 1
if [ "$ACTION" = download ]; then
    TMP="$BASE/downloaded-update.new"
    rm -rf "$TMP"
    mkdir -p "$TMP"
    trap 'rm -rf "$TMP"' EXIT
    for file in version.txt release-name.txt madora-ui madora-assets.zip CHANGELOG.md; do
        curl -fLsS --connect-timeout 15 --max-time 900 "$RELEASE/$file" -o "$TMP/$file"
        [ -s "$TMP/$file" ]
    done
    unzip -tq "$TMP/madora-assets.zip" >/dev/null
    unzip -Z1 "$TMP/madora-assets.zip" | grep -q '^assets/'
    rm -rf "$CACHE"
    mv "$TMP" "$CACHE"
    trap - EXIT
    echo "Descarga preparada. Instálala desde Ajustes > Software."
elif [ "$ACTION" = install ]; then
    [ -s "$CACHE/madora-ui" ] && [ -s "$CACHE/version.txt" ] && [ -s "$CACHE/madora-assets.zip" ]
    unzip -tq "$CACHE/madora-assets.zip" >/dev/null
    WORK="$(mktemp -d /tmp/madora-update.XXXXXX)"
    trap 'rm -rf "$WORK"' EXIT
    unzip -q "$CACHE/madora-assets.zip" -d "$WORK"
    [ -d "$WORK/assets" ]
    STAGE="$BASE/update-staging"
    rm -rf "$STAGE.new"
    mkdir -p "$STAGE.new"
    cp "$CACHE/madora-ui" "$STAGE.new/madora-ui"
    chmod 755 "$STAGE.new/madora-ui"
    cp -a "$WORK/assets" "$STAGE.new/assets"
    cp "$CACHE/version.txt" "$CACHE/CHANGELOG.md" "$STAGE.new/"
    rm -rf "$STAGE"
    mv "$STAGE.new" "$STAGE"
    touch "$BASE/update.flag"
    echo "Instalando actualización. Reiniciando…"
    sleep 2
    if command -v sudo >/dev/null 2>&1; then sudo reboot; else reboot; fi
else
    exit 2
fi

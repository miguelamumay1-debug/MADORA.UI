#!/bin/bash
set -u

RELEASE="https://github.com/miguelamumay1-debug/MADORA.UI/releases/latest/download"
ROM_ROOT="${1:-/roms}"
[ ! -d "$ROM_ROOT/madora" ] && [ -d "/roms2/madora" ] && ROM_ROOT="/roms2"
MADORA_DIR="$ROM_ROOT/madora"
STATE="$MADORA_DIR/update-check.txt"
TMP="$(mktemp /tmp/madora-check.XXXXXX)"
trap 'rm -f "$TMP" "$STATE.new"' EXIT

write_state() {
    printf '%s\n%s\n%s\n' "$1" "${2:-}" "${3:-}" > "$STATE.new" && mv "$STATE.new" "$STATE"
}

if ! command -v curl >/dev/null 2>&1; then
    write_state error "" "curl no está disponible"
    exit 0
fi

if ! curl -fLsS --connect-timeout 12 --max-time 35 "$RELEASE/version.txt" -o "$TMP"; then
    write_state offline "" "GitHub no respondió. Comprueba Wi-Fi e inténtalo otra vez."
    exit 0
fi

LATEST="$(tr -d '\r\n ' < "$TMP")"
if [ -z "$LATEST" ]; then
    write_state error "" "GitHub devolvió una versión vacía."
    exit 0
fi

INSTALLED=""
for VERSION_FILE in /opt/madora/version.txt "$MADORA_DIR/version.txt"; do
    if [ -s "$VERSION_FILE" ]; then
        INSTALLED="$(tr -d '\r\n ' < "$VERSION_FILE")"
        break
    fi
done

if [ -z "$INSTALLED" ] || [ "$LATEST" != "$INSTALLED" ]; then
    write_state available "$LATEST"
else
    write_state current "$LATEST"
fi

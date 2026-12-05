#!/bin/bash
set -euo pipefail

RELEASE="https://github.com/miguelamumay1-debug/MADORA.UI/releases/latest/download"
ROM_ROOT="/roms"
[ ! -d "$ROM_ROOT/madora" ] && [ -d "/roms2/madora" ] && ROM_ROOT="/roms2"
MADORA_DIR="$ROM_ROOT/madora"
STAGE="$MADORA_DIR/update-staging"
WORK="$(mktemp -d /tmp/madora-update.XXXXXX)"
cleanup() { rm -rf "$WORK"; }
trap cleanup EXIT

fail() { echo "No se pudo completar la actualización: $*"; sleep 4; exit 1; }
[ -d "$MADORA_DIR" ] || fail "no se encontró la carpeta de Madora en EASYROMS."
command -v curl >/dev/null 2>&1 || fail "curl no está instalado."
command -v unzip >/dev/null 2>&1 || fail "unzip no está instalado."

echo "Buscando la versión más reciente de Madora…"
curl -fLsS --connect-timeout 15 --max-time 180 "$RELEASE/madora-ui" -o "$WORK/madora-ui" || fail "no hubo conexión con GitHub."
curl -fLsS --connect-timeout 15 --max-time 180 "$RELEASE/madora-assets.zip" -o "$WORK/madora-assets.zip" || fail "no se descargaron los recursos."
curl -fLsS --connect-timeout 15 --max-time 30 "$RELEASE/version.txt" -o "$WORK/version.txt" || fail "no se pudo comprobar la versión."
curl -fLsS --connect-timeout 15 --max-time 30 "$RELEASE/CHANGELOG.md" -o "$WORK/CHANGELOG.md" || printf 'Cambios de esta versión disponibles en GitHub Releases.\n' > "$WORK/CHANGELOG.md"

[ -s "$WORK/madora-ui" ] || fail "el archivo de Madora llegó vacío."
[ -s "$WORK/madora-assets.zip" ] || fail "el paquete de recursos llegó vacío."
unzip -tq "$WORK/madora-assets.zip" >/dev/null || fail "el paquete de recursos está dañado."
mkdir -p "$WORK/payload"
unzip -q "$WORK/madora-assets.zip" -d "$WORK/payload"
[ -d "$WORK/payload/assets" ] || fail "el paquete no contiene la carpeta de recursos."
chmod 755 "$WORK/madora-ui"

echo "Preparando instalación para el próximo arranque…"
rm -rf "$STAGE.new"
mkdir -p "$STAGE.new"
cp "$WORK/madora-ui" "$STAGE.new/madora-ui"
cp -a "$WORK/payload/assets" "$STAGE.new/assets"
cp "$WORK/version.txt" "$STAGE.new/version.txt"
cp "$WORK/CHANGELOG.md" "$STAGE.new/CHANGELOG.md"
rm -rf "$STAGE"
mv "$STAGE.new" "$STAGE"
touch "$MADORA_DIR/update.flag"

echo "Actualización descargada y validada."
echo "Cambios incluidos:"
cat "$WORK/CHANGELOG.md"
echo "Reiniciando para aplicar la actualización…"
sleep 3
if command -v sudo >/dev/null 2>&1; then sudo reboot || fail "los archivos están preparados; reinicia la consola desde Ajustes."
else reboot || fail "los archivos están preparados; reinicia la consola desde Ajustes."; fi

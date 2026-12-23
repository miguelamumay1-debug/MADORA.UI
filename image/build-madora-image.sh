#!/usr/bin/env bash
set -euo pipefail

usage() {
    cat <<'EOF'
Uso:
  sudo ./image/build-madora-image.sh ArkOS4Clone-20261126.img.xz [salida.img.xz]

Requiere Linux ARM64 o x86_64 con xz, losetup, mount, umount, rsync, parted,
e2fsck y utilidades FAT/NTFS. Construye una imagen de SD Madora sin modificar
el archivo fuente. No escribe directamente en ninguna tarjeta SD.
EOF
}

if [[ ${1:-} == "-h" || ${1:-} == "--help" ]]; then usage; exit 0; fi
if [[ $# -lt 1 || $# -gt 2 ]]; then usage >&2; exit 2; fi
if [[ $EUID -ne 0 ]]; then echo "Ejecuta este constructor con sudo/root." >&2; exit 1; fi

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
REPO_DIR="$(cd -- "$SCRIPT_DIR/.." && pwd)"
SOURCE="$(realpath -- "$1")"
SOURCE_NAME="$(basename -- "$SOURCE")"
OUTPUT="$(realpath -m -- "${2:-${SOURCE%.img.xz}-madora.img.xz}")"

if [[ ! -f "$SOURCE" || "$SOURCE" == "$OUTPUT" || "$OUTPUT" == *.img ]]; then
    echo "La fuente debe existir y la salida debe ser un nombre distinto terminado en .img.xz." >&2
    exit 1
fi
if [[ "$SOURCE_NAME" != *.img.xz ]]; then
    echo "La base esperada es una imagen de disco comprimida .img.xz (no una ISO)." >&2
    exit 1
fi
if [[ -e "$OUTPUT" || -e "$OUTPUT.sha256" ]]; then
    echo "La salida ya existe; elige otra ruta para no sobrescribir archivos." >&2
    exit 1
fi
if [[ ! -d "$REPO_DIR/assets" ]]; then echo "No se encontró assets/ en $REPO_DIR." >&2; exit 1; fi

MADORA_BIN=""
for candidate in "$REPO_DIR/build/madora-ui" "$REPO_DIR/madora-ui"; do
    if [[ -x "$candidate" ]] && readelf -h "$candidate" 2>/dev/null | grep -q 'AArch64'; then
        MADORA_BIN="$candidate"
        break
    fi
done
if [[ -z "$MADORA_BIN" ]]; then
    echo "Falta un binario madora-ui ejecutable para ARM64. Compílalo en build/madora-ui o colócalo en la raíz del proyecto." >&2
    exit 1
fi

for tool in xz losetup mount umount rsync parted e2fsck fsck.vfat; do
    command -v "$tool" >/dev/null 2>&1 || { echo "Falta la herramienta requerida: $tool" >&2; exit 1; }
done

if [[ "$SOURCE" == "$OUTPUT" ]]; then echo "La salida no puede sobrescribir la base." >&2; exit 1; fi
mkdir -p "$(dirname -- "$OUTPUT")"
WORK="$(mktemp -d "${TMPDIR:-/tmp}/madora-image.XXXXXXXX")"
RAW="$WORK/madora-doggy.img"
MNT="$WORK/mnt"
mkdir -p "$MNT/boot" "$MNT/root" "$MNT/easyroms"
LOOP=""

cleanup() {
    set +e
    sync
    mountpoint -q "$MNT/easyroms" && umount "$MNT/easyroms"
    mountpoint -q "$MNT/boot" && umount "$MNT/boot"
    mountpoint -q "$MNT/root" && umount "$MNT/root"
    if [[ -n "$LOOP" ]]; then losetup -d "$LOOP"; fi
    rm -rf -- "$WORK"
}
trap cleanup EXIT

echo "Verificando la imagen base..."
xz -t -- "$SOURCE"
echo "Descomprimiendo en una copia de trabajo con bloques vacíos dispersos..."
xz -dc -- "$SOURCE" | dd of="$RAW" bs=4M conv=sparse,fsync status=progress

LOOP="$(losetup --find --show --partscan "$RAW")"
udevadm settle 2>/dev/null || true
P1="${LOOP}p1"
P2="${LOOP}p2"
P3="${LOOP}p3"
for partition in "$P1" "$P2" "$P3"; do
    if [[ ! -b "$partition" ]]; then
        echo "La base no presenta las tres particiones esperadas (BOOT, Linux, EASYROMS)." >&2
        exit 1
    fi
done

mount -o rw "$P2" "$MNT/root"
mount -o rw "$P1" "$MNT/boot"
if ! mount -t ntfs3 -o rw "$P3" "$MNT/easyroms"; then
    if command -v ntfs-3g >/dev/null 2>&1; then
        ntfs-3g -o rw "$P3" "$MNT/easyroms"
    else
        echo "No pude montar EASYROMS. Instala/activa el soporte NTFS del sistema constructor." >&2
        exit 1
    fi
fi
ES_REL=""
for path in usr/bin/emulationstation/emulationstation.sh usr/local/bin/emulationstation.sh; do
    if [[ -f "$MNT/root/$path" ]]; then ES_REL="$path"; break; fi
done
if [[ -z "$ES_REL" ]]; then
    echo "No encontré el lanzador de EmulationStation; no se generará una imagen incompleta." >&2
    exit 1
fi

echo "Instalando Madora Doggy en la copia de trabajo..."
if [[ -f "$REPO_DIR/boot/madora-doggy.bmp" && -f "$MNT/boot/logo.bmp" ]]; then
    read -r custom_width custom_height < <(od -An -tu4 -j18 -N8 "$REPO_DIR/boot/madora-doggy.bmp")
    read -r source_width source_height < <(od -An -tu4 -j18 -N8 "$MNT/boot/logo.bmp")
    read -r custom_depth < <(od -An -tu2 -j28 -N2 "$REPO_DIR/boot/madora-doggy.bmp")
    read -r source_depth < <(od -An -tu2 -j28 -N2 "$MNT/boot/logo.bmp")
    if [[ "$custom_width" == "$source_width" && "$custom_height" == "$source_height" && "$custom_depth" == "$source_depth" ]]; then
        if [[ ! -f "$MNT/boot/logo.bmp.bak" ]]; then cp -a "$MNT/boot/logo.bmp" "$MNT/boot/logo.bmp.bak"; fi
        install -m 0644 "$REPO_DIR/boot/madora-doggy.bmp" "$MNT/boot/logo.bmp"
        echo "Se aplicó el logo de arranque Madora Doggy (${custom_width}×${custom_height}, ${custom_depth} bit)."
    else
        echo "Se conserva el logo base porque el perfil usa ${source_width}×${source_height}, ${source_depth} bit."
    fi
fi
install -d "$MNT/root/opt/madora" "$MNT/easyroms/madora"
install -m 0755 "$MADORA_BIN" "$MNT/root/opt/madora/madora-ui"
mkdir -p "$MNT/root/opt/madora/assets"
rsync -a "$REPO_DIR/assets/" "$MNT/root/opt/madora/assets/"
install -m 0644 "$REPO_DIR/CHANGELOG.md" "$MNT/root/opt/madora/CHANGELOG.md"
install -d "$MNT/root/usr/share/doc/madora/licenses"
install -m 0644 "$SCRIPT_DIR/licenses/ARKOS4CLONE-MIT.txt" "$MNT/root/usr/share/doc/madora/licenses/ARKOS4CLONE-MIT.txt"

ES_PATH="$MNT/root/$ES_REL"
if [[ ! -f "$ES_PATH.bak" ]]; then cp -a "$ES_PATH" "$ES_PATH.bak"; fi
sed "s|@EMULATIONSTATION_LAUNCHER@|/$ES_REL|g" "$SCRIPT_DIR/madora-launcher.sh" > "$ES_PATH"
chmod --reference="$ES_PATH.bak" "$ES_PATH"

cat > "$MNT/easyroms/madora/IMAGE-INFO.txt" <<EOF
Madora Doggy
Base: ArkOS4Clone 20261126 (RK3326)
Construida desde: $SOURCE_NAME
Se conservó la selección de modelo/DTB del firmware base.
No se añadieron ROMs ni BIOS.
EOF

sync
umount "$MNT/easyroms"
umount "$MNT/boot"
umount "$MNT/root"

echo "Comprobando los sistemas de archivos..."
fsck.vfat -n "$P1"
e2fsck -fn "$P2"
losetup -d "$LOOP"
LOOP=""

echo "Comprimiendo la imagen Madora..."
TEMP_OUTPUT="$WORK/$(basename -- "$OUTPUT")"
xz -T0 -6 --check=crc64 -c -- "$RAW" > "$TEMP_OUTPUT"
xz -t -- "$TEMP_OUTPUT"
mv -- "$TEMP_OUTPUT" "$OUTPUT"
sha256sum -- "$OUTPUT" > "$OUTPUT.sha256"
echo "Imagen lista: $OUTPUT"
echo "SHA-256: $(cut -d ' ' -f 1 "$OUTPUT.sha256")"

#!/bin/bash
# Madora 1.0 AERO RAY activation with visible status and a persistent log.
set -u

ROMS_DIR=/roms
[ -d "$ROMS_DIR/madora" ] || [ ! -d /roms2/madora ] || ROMS_DIR=/roms2
MADORA_SRC="$ROMS_DIR/madora"
OPT_DIR=/opt/madora
LOG_FILE="$MADORA_SRC/activation.log"
TOTAL=6
STEP=0
TMP_DIR="/tmp/madora-activation-$$"
trap 'rm -rf "$TMP_DIR"' EXIT HUP INT TERM

root_run() {
    if [ "$(id -u)" -eq 0 ]; then "$@"
    elif command -v sudo >/dev/null 2>&1; then sudo "$@"
    else return 127
    fi
}
screen() {
    command -v clear >/dev/null 2>&1 && clear || true
    printf '\033[1;36m╭────────────────────────────────────────────╮\033[0m\n'
    printf '\033[1;36m│       MADORA 1.0 AERO RAY · ALPHA          │\033[0m\n'
    printf '\033[1;36m╰────────────────────────────────────────────╯\033[0m\n\n'
    printf 'Registro: %s\n\n' "$LOG_FILE"
}
progress() {
    STEP=$((STEP + 1))
    printf '\033[1;34m[%s/%s · %s%%]\033[0m %s\n  %s\n' "$STEP" "$TOTAL" "$((STEP * 100 / TOTAL))" "$1" "$2"
    printf '[%s] %s — %s\n' "$(date '+%F %T')" "$1" "$2" >> "$LOG_FILE"
}
fail() {
    printf '\n\033[1;31mERROR: %s\033[0m\nLog: %s\n' "$1" "$LOG_FILE"
    printf '[%s] ERROR: %s\n' "$(date '+%F %T')" "$1" >> "$LOG_FILE"
    printf 'EmulationStation no se reemplazará si falla esta instalación.\n'
    sleep 10
    exit 1
}

mkdir -p "$MADORA_SRC" 2>/dev/null || true
touch "$LOG_FILE" 2>/dev/null || LOG_FILE=/tmp/madora-activation.log
printf '\n[%s] Activador Madora 2.0 iniciado\n' "$(date '+%F %T')" >> "$LOG_FILE"
screen

progress "Detectar instalación" "Buscando Madora en EASYROMS."
if [ ! -s "$MADORA_SRC/madora-ui" ] && [ -s /roms2/madora/madora-ui ]; then
    ROMS_DIR=/roms2
    MADORA_SRC=/roms2/madora
    LOG_FILE="$MADORA_SRC/activation.log"
    mkdir -p "$MADORA_SRC" 2>/dev/null || true
    touch "$LOG_FILE" 2>/dev/null || LOG_FILE=/tmp/madora-activation.log
fi
[ -s "$MADORA_SRC/madora-ui" ] || fail "No se encontró el ejecutable en $MADORA_SRC."
[ -d "$MADORA_SRC/assets" ] || fail "No se encontró la carpeta assets."

progress "Preparar archivos" "Copiando la interfaz y comprobando recursos."
mkdir -p "$TMP_DIR" || fail "No se pudo crear la carpeta temporal."
cp "$MADORA_SRC/madora-ui" "$TMP_DIR/madora-ui.new" || fail "No se pudo copiar madora-ui."
cp -a "$MADORA_SRC/assets" "$TMP_DIR/assets.new" || fail "No se pudieron copiar los recursos."
[ -s "$TMP_DIR/madora-ui.new" ] || fail "El ejecutable está vacío."
[ -s "$TMP_DIR/assets.new/version.txt" ] || fail "Los recursos no incluyen una versión válida."

progress "Instalar Madora" "Actualizando /opt/madora con respaldo temporal."
root_run mkdir -p "$OPT_DIR" || fail "No se pudo preparar /opt/madora."
root_run cp "$TMP_DIR/madora-ui.new" "$OPT_DIR/madora-ui.new" || fail "Falló la copia del ejecutable."
root_run chmod 0755 "$OPT_DIR/madora-ui.new" || fail "Falló el permiso de ejecución."
root_run rm -rf "$OPT_DIR/assets.new" || fail "No se pudo limpiar la preparación anterior."
root_run cp -a "$TMP_DIR/assets.new" "$OPT_DIR/assets.new" || fail "Falló la copia de assets."
root_run rm -rf "$OPT_DIR/assets.previous" "$OPT_DIR/madora-ui.previous" || fail "No se pudo preparar el respaldo."
if [ -f "$OPT_DIR/madora-ui" ]; then
    root_run mv "$OPT_DIR/madora-ui" "$OPT_DIR/madora-ui.previous" || fail "No se pudo mover la interfaz anterior al respaldo."
fi
if [ -d "$OPT_DIR/assets" ]; then
    root_run mv "$OPT_DIR/assets" "$OPT_DIR/assets.previous" || {
        [ ! -f "$OPT_DIR/madora-ui.previous" ] || root_run mv "$OPT_DIR/madora-ui.previous" "$OPT_DIR/madora-ui"
        fail "No se pudieron mover los recursos anteriores al respaldo."
    }
fi
if ! root_run mv -f "$OPT_DIR/madora-ui.new" "$OPT_DIR/madora-ui" || ! root_run mv "$OPT_DIR/assets.new" "$OPT_DIR/assets"; then
    root_run rm -rf "$OPT_DIR/assets" "$OPT_DIR/madora-ui"
    [ ! -f "$OPT_DIR/madora-ui.previous" ] || root_run mv "$OPT_DIR/madora-ui.previous" "$OPT_DIR/madora-ui"
    [ ! -d "$OPT_DIR/assets.previous" ] || root_run mv "$OPT_DIR/assets.previous" "$OPT_DIR/assets"
    fail "Falló la activación. Se intentó recuperar la versión anterior."
fi
root_run chmod 0755 "$OPT_DIR/madora-ui" || fail "No se pudo habilitar Madora."
if id ark >/dev/null 2>&1; then root_run chown -R ark:ark "$OPT_DIR" || fail "No se pudieron asignar permisos al usuario ark."; fi
rm -rf "$TMP_DIR"

progress "Localizar EmulationStation" "Buscando el lanzador original."
ES_SH=""
for candidate in /usr/bin/emulationstation/emulationstation.sh /usr/local/bin/emulationstation.sh; do
    if [ -f "$candidate" ]; then ES_SH="$candidate"; break; fi
done
[ -n "$ES_SH" ] || fail "No se encontró emulationstation.sh."
[ -f "$ES_SH.bak" ] || root_run cp "$ES_SH" "$ES_SH.bak" || fail "No se pudo respaldar EmulationStation."

progress "Configurar el inicio" "Instalando el lanzador con estados y registro de errores."
mkdir -p "$TMP_DIR" || fail "No se pudo crear una carpeta temporal."
WRAPPER="$TMP_DIR/emulationstation.sh"
cat > "$WRAPPER" <<'MADORA_WRAPPER'
#!/bin/bash
ROMS_DIR=/roms
[ -d "$ROMS_DIR/madora" ] || [ ! -d /roms2/madora ] || ROMS_DIR=/roms2
MADORA_SRC="$ROMS_DIR/madora"
OPT_DIR=/opt/madora
LOG_FILE="$MADORA_SRC/activation.log"
ES_SH="$0"
root_run() {
    if [ "$(id -u)" -eq 0 ]; then "$@"
    elif command -v sudo >/dev/null 2>&1; then sudo "$@"
    else return 127
    fi
}
screen() {
    command -v clear >/dev/null 2>&1 && clear || true
    printf '\033[1;36m╭────────────────────────────────────────────╮\033[0m\n'
    printf '\033[1;36m│       MADORA 1.0 AERO RAY · ALPHA          │\033[0m\n'
    printf '\033[1;36m╰────────────────────────────────────────────╯\033[0m\n\n'
}
log() { printf '[%s] %s\n' "$(date '+%F %T')" "$*" >> "$LOG_FILE"; }
report_error() {
    screen
    printf '\033[1;31mERROR: %s\033[0m\n\n' "$1"
    printf 'Registro: %s\nSe intentará iniciar la versión anterior.\n' "$LOG_FILE"
    log "ERROR: $1"
    sleep 5
}
apply_package() {
    source_dir="$1"
    [ -s "$source_dir/madora-ui" ] && [ -d "$source_dir/assets" ] && [ -s "$source_dir/assets/version.txt" ] || return 1
    root_run mkdir -p "$OPT_DIR" &&
    root_run cp "$source_dir/madora-ui" "$OPT_DIR/madora-ui.new" &&
    root_run chmod 0755 "$OPT_DIR/madora-ui.new" &&
    root_run rm -rf "$OPT_DIR/assets.new" &&
    root_run cp -a "$source_dir/assets" "$OPT_DIR/assets.new" || return 1
    root_run rm -rf "$OPT_DIR/assets.previous" "$OPT_DIR/madora-ui.previous" || return 1
    [ ! -f "$OPT_DIR/madora-ui" ] || root_run mv "$OPT_DIR/madora-ui" "$OPT_DIR/madora-ui.previous" || return 1
    [ ! -d "$OPT_DIR/assets" ] || root_run mv "$OPT_DIR/assets" "$OPT_DIR/assets.previous" || {
        [ ! -f "$OPT_DIR/madora-ui.previous" ] || root_run mv "$OPT_DIR/madora-ui.previous" "$OPT_DIR/madora-ui"
        return 1
    }
    if root_run mv -f "$OPT_DIR/madora-ui.new" "$OPT_DIR/madora-ui" && root_run mv "$OPT_DIR/assets.new" "$OPT_DIR/assets"; then
        # Keep the last known-good copy until the new UI actually exits cleanly.
        return 0
    fi
    root_run rm -rf "$OPT_DIR/assets" "$OPT_DIR/madora-ui"
    [ ! -f "$OPT_DIR/madora-ui.previous" ] || root_run mv "$OPT_DIR/madora-ui.previous" "$OPT_DIR/madora-ui"
    [ ! -d "$OPT_DIR/assets.previous" ] || root_run mv "$OPT_DIR/assets.previous" "$OPT_DIR/assets"
    return 1
}

if [ -f "$MADORA_SRC/restore_es.flag" ] && [ -f "$ES_SH.bak" ]; then
    screen
    printf '[1/1] Restaurando EmulationStation original…\n'
    log "Restaurando EmulationStation desde el respaldo."
    rm -f "$MADORA_SRC/restore_es.flag"
    root_run cp "$ES_SH.bak" "$ES_SH" && root_run chmod 0755 "$ES_SH" || report_error "falló la restauración de EmulationStation"
    exec "$ES_SH" "$@"
fi

if [ -f "$MADORA_SRC/update.flag" ]; then
    screen
    printf '[1/3] Preparando actualización…\n'
    STAGE="$MADORA_SRC/update-staging"
    if [ -s "$STAGE/madora-ui" ] && [ -d "$STAGE/assets" ]; then
        printf '[2/3] Copiando la interfaz y sus recursos…\n'
        if apply_package "$STAGE"; then
            root_run cp "$STAGE/version.txt" "$OPT_DIR/version.txt" 2>/dev/null || true
            rm -f "$MADORA_SRC/update.flag"
            root_run rm -rf "$STAGE"
            log "Actualización instalada correctamente."
            printf '[3/3] Lista. Reiniciando consola…\n'
            sleep 2
            if root_run systemctl reboot; then exit 0; fi
            report_error "falló el reinicio automático"
            exit 1
        fi
        report_error "no se pudo copiar la actualización; se conserva el respaldo"
    elif [ -s "$MADORA_SRC/madora-ui" ] && [ -d "$MADORA_SRC/assets" ]; then
        printf '[2/3] Aplicando archivos de actualización…\n'
        if apply_package "$MADORA_SRC"; then
            rm -f "$MADORA_SRC/update.flag"
            log "Actualización instalada desde EASYROMS."
            printf '[3/3] Lista. Reiniciando consola…\n'
            sleep 2
            if root_run systemctl reboot; then exit 0; fi
            report_error "falló el reinicio automático"
            exit 1
        fi
        report_error "falló la actualización; se conserva la versión anterior"
    else
        rm -f "$MADORA_SRC/update.flag"
        report_error "la marca de actualización no tiene un paquete completo"
    fi
fi

screen
printf '[1/1] Abriendo Madora…\n'
log "Iniciando Madora desde $OPT_DIR."
if [ ! -x "$OPT_DIR/madora-ui" ]; then
    report_error "no hay ejecutable en $OPT_DIR"
    [ ! -f "$ES_SH.bak" ] || exec "$ES_SH.bak" "$@"
    exit 1
fi
cd "$OPT_DIR" || { report_error "no se pudo abrir $OPT_DIR"; exit 1; }
./madora-ui "$@" >> "$LOG_FILE" 2>&1
result=$?
log "Madora finalizó con código $result."
if [ "$result" -eq 0 ]; then
    root_run rm -rf "$OPT_DIR/assets.previous" "$OPT_DIR/madora-ui.previous"
else
    if [ -f "$OPT_DIR/madora-ui.previous" ] && [ -d "$OPT_DIR/assets.previous" ]; then
        report_error "Madora no inició correctamente; restaurando la versión anterior."
        root_run rm -rf "$OPT_DIR/assets" "$OPT_DIR/madora-ui"
        root_run mv "$OPT_DIR/madora-ui.previous" "$OPT_DIR/madora-ui"
        root_run mv "$OPT_DIR/assets.previous" "$OPT_DIR/assets"
    else
        report_error "Madora finalizó con código $result"
    fi
fi
exit "$result"
MADORA_WRAPPER
root_run install -m 0755 "$WRAPPER" "$ES_SH" || fail "No se pudo instalar el lanzador de Madora."
rm -rf "$TMP_DIR"

progress "Finalizar" "Activación lista; preparando el reinicio."
printf '[%s] Madora 1.0 AERO RAY instalado. Se conserva una copia de reversión hasta un arranque correcto. Lanzador de respaldo: %s.bak\n' "$(date '+%F %T')" "$ES_SH" >> "$LOG_FILE"
printf '\n\033[1;32mMadora quedó instalada.\033[0m\nRegistro: %s\n' "$LOG_FILE"
printf 'Reiniciando para abrir Madora…\n'
sleep 2
root_run systemctl reboot || fail "El reinicio falló. Reinicia la consola manualmente."
exit 0

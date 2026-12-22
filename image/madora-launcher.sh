#!/bin/bash
# Installed as the EmulationStation launcher in a prebuilt Madora image.
set -u

ROMS_DIR="/roms"
if [ ! -d "$ROMS_DIR/madora" ] && [ -d "/roms2/madora" ]; then
    ROMS_DIR="/roms2"
fi
MADORA_SRC="$ROMS_DIR/madora"
ES_SH="@EMULATIONSTATION_LAUNCHER@"
ES_BACKUP="${ES_SH}.bak"

if [ -f "$MADORA_SRC/restore_es.flag" ] && [ -f "$ES_BACKUP" ]; then
    rm -f "$MADORA_SRC/restore_es.flag"
    sudo cp "$ES_BACKUP" "$ES_SH"
    sudo chmod +x "$ES_SH"
    exec "$ES_SH" "$@"
fi

if [ -f "$MADORA_SRC/update.flag" ] && [ -f "$MADORA_SRC/update-staging/madora-ui" ] && [ -d "$MADORA_SRC/update-staging/assets" ]; then
    clear
    echo "Instalando actualizaciones de Madora; espera, por favor..."
    if sudo mkdir -p /opt/madora && \
       sudo cp "$MADORA_SRC/update-staging/madora-ui" /opt/madora/madora-ui.new && \
       sudo chmod +x /opt/madora/madora-ui.new && \
       sudo cp -a "$MADORA_SRC/update-staging/assets" /opt/madora/assets.new; then
        [ ! -f /opt/madora/madora-ui ] || sudo mv /opt/madora/madora-ui /opt/madora/madora-ui.previous
        [ ! -d /opt/madora/assets ] || sudo mv /opt/madora/assets /opt/madora/assets.previous
        if sudo mv /opt/madora/madora-ui.new /opt/madora/madora-ui && sudo mv /opt/madora/assets.new /opt/madora/assets; then
            sudo cp "$MADORA_SRC/update-staging/version.txt" /opt/madora/version.txt 2>/dev/null || true
            rm -f "$MADORA_SRC/update.flag"
            rm -rf "$MADORA_SRC/update-staging"
            sudo rm -rf /opt/madora/assets.previous /opt/madora/madora-ui.previous
            sleep 2
            sudo systemctl reboot
            exit 0
        fi
        [ ! -d /opt/madora/assets.previous ] || sudo mv /opt/madora/assets.previous /opt/madora/assets
        [ ! -f /opt/madora/madora-ui.previous ] || sudo mv /opt/madora/madora-ui.previous /opt/madora/madora-ui
    fi
    sudo rm -rf /opt/madora/assets.new /opt/madora/madora-ui.new
    rm -f "$MADORA_SRC/update.flag"
    echo "No se pudo instalar la actualización; se abrirá la versión actual."
    sleep 2
fi

if [ ! -x /opt/madora/madora-ui ]; then
    echo "No se encontró Madora UI; se iniciará EmulationStation."
    sleep 2
    exec "$ES_BACKUP" "$@"
fi

cd /opt/madora
exec ./madora-ui

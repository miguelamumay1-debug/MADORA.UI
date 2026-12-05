#!/bin/bash
# Activar Madora UI en dArkOS / ArkOS (RK3326)

ROMS_DIR="/roms"
if [ ! -f "$ROMS_DIR/madora/madora-ui" ] && [ -f "/roms2/madora/madora-ui" ]; then
    ROMS_DIR="/roms2"
fi

MADORA_SRC="$ROMS_DIR/madora"
OPT_DIR="/opt/madora"

if [ ! -f "$MADORA_SRC/madora-ui" ]; then
    clear
    echo "============================================="
    echo " ERROR: No se encontro $MADORA_SRC/madora-ui"
    echo "============================================="
    echo " Descarga 'madora-ui-arm64' de GitHub Actions,"
    echo " pon 'madora-ui' junto a MADORA INSTALLER.exe"
    echo " y vuelve a instalar en la SD."
    sleep 6
    exit 1
fi

sudo mkdir -p "$OPT_DIR"
sudo cp -r "$MADORA_SRC/"* "$OPT_DIR/"
sudo chmod +x "$OPT_DIR/madora-ui"
sudo chown -R ark:ark "$OPT_DIR" 2>/dev/null || true

# Detectar script real de EmulationStation en dArkOS / ArkOS
ES_SH=""
for p in /usr/bin/emulationstation/emulationstation.sh /usr/local/bin/emulationstation.sh; do
    if [ -f "$p" ]; then
        ES_SH="$p"
        break
    fi
done

if [ -z "$ES_SH" ]; then
    echo "ERROR: No se encontro emulationstation.sh en el sistema."
    sleep 5
    exit 1
fi

if [ ! -f "${ES_SH}.bak" ]; then
    sudo cp "$ES_SH" "${ES_SH}.bak"
fi

cat << EOF | sudo tee "$ES_SH" > /dev/null
#!/bin/bash
ROMS_DIR="/roms"
[ ! -d "\$ROMS_DIR/madora" ] && [ -d "/roms2/madora" ] && ROMS_DIR="/roms2"
MADORA_SRC="\$ROMS_DIR/madora"

if [ -f "\$MADORA_SRC/restore_es.flag" ] && [ -f "${ES_SH}.bak" ]; then
    rm -f "\$MADORA_SRC/restore_es.flag"
    sudo cp "${ES_SH}.bak" "$ES_SH"
    sudo chmod +x "$ES_SH"
    exec "$ES_SH" "\$@"
fi

if [ -f "\$MADORA_SRC/update.flag" ] && [ ! -f "\$MADORA_SRC/update-staging/madora-ui" ] && [ -f "\$MADORA_SRC/madora-ui" ]; then
    sudo mkdir -p /opt/madora
    sudo cp -r "\$MADORA_SRC/"* /opt/madora/
    sudo chmod +x /opt/madora/madora-ui
    rm -f "\$MADORA_SRC/update.flag"
fi

if [ -f "\$MADORA_SRC/update.flag" ] && [ -f "\$MADORA_SRC/update-staging/madora-ui" ] && [ -d "\$MADORA_SRC/update-staging/assets" ]; then
    sudo mkdir -p /opt/madora
    if sudo cp "\$MADORA_SRC/update-staging/madora-ui" /opt/madora/madora-ui.new && sudo chmod +x /opt/madora/madora-ui.new; then
        sudo mv /opt/madora/madora-ui.new /opt/madora/madora-ui
        sudo rm -rf /opt/madora/assets.new /opt/madora/assets.previous
        if sudo cp -a "\$MADORA_SRC/update-staging/assets" /opt/madora/assets.new; then
            [ ! -d /opt/madora/assets ] || sudo mv /opt/madora/assets /opt/madora/assets.previous
            if sudo mv /opt/madora/assets.new /opt/madora/assets; then
                sudo cp "\$MADORA_SRC/update-staging/version.txt" /opt/madora/version.txt 2>/dev/null || true
                sudo rm -f "\$MADORA_SRC/update.flag"
                sudo rm -rf "\$MADORA_SRC/update-staging" /opt/madora/assets.previous
            else
                [ ! -d /opt/madora/assets.previous ] || sudo mv /opt/madora/assets.previous /opt/madora/assets
            fi
        fi
    fi
fi

cd /opt/madora
exec ./madora-ui
EOF
sudo chmod +x "$ES_SH"

echo "Madora UI activado! Reiniciando..."
sleep 2
sudo systemctl reboot

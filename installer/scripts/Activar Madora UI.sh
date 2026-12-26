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
    clear
    echo "============================================="
    echo " INSTALANDO ACTUALIZACIONES DE MADORA"
    echo "============================================="
    sudo mkdir -p /opt/madora
    sudo cp -r "\$MADORA_SRC/"* /opt/madora/
    sudo chmod +x /opt/madora/madora-ui
    rm -f "\$MADORA_SRC/update.flag"
    echo "Actualización instalada. Reiniciando la consola..."
    sleep 2
    sudo systemctl reboot
    exit 0
fi

if [ -f "\$MADORA_SRC/update.flag" ] && [ -f "\$MADORA_SRC/update-staging/madora-ui" ] && [ -d "\$MADORA_SRC/update-staging/assets" ]; then
    clear
    echo "============================================="
    echo " INSTALANDO ACTUALIZACIONES DE MADORA"
    echo "============================================="
    echo "Aplicando Madora Doggy; espera, por favor..."
    sudo mkdir -p /opt/madora
    sudo rm -rf /opt/madora/assets.new /opt/madora/assets.previous /opt/madora/madora-ui.previous
    if sudo cp "\$MADORA_SRC/update-staging/madora-ui" /opt/madora/madora-ui.new && \
       sudo chmod +x /opt/madora/madora-ui.new && \
       sudo cp -a "\$MADORA_SRC/update-staging/assets" /opt/madora/assets.new; then
        [ ! -f /opt/madora/madora-ui ] || sudo mv /opt/madora/madora-ui /opt/madora/madora-ui.previous
        [ ! -d /opt/madora/assets ] || sudo mv /opt/madora/assets /opt/madora/assets.previous
        if sudo mv /opt/madora/madora-ui.new /opt/madora/madora-ui && sudo mv /opt/madora/assets.new /opt/madora/assets; then
            sudo cp "\$MADORA_SRC/update-staging/version.txt" /opt/madora/version.txt 2>/dev/null || true
            sudo rm -f "\$MADORA_SRC/update.flag"
            sudo rm -rf "\$MADORA_SRC/update-staging" /opt/madora/assets.previous /opt/madora/madora-ui.previous
            echo "Actualización instalada correctamente. Reiniciando..."
            sleep 2
            sudo systemctl reboot
            exit 0
        fi
        [ ! -d /opt/madora/assets.previous ] || sudo mv /opt/madora/assets.previous /opt/madora/assets
        [ ! -f /opt/madora/madora-ui.previous ] || sudo mv /opt/madora/madora-ui.previous /opt/madora/madora-ui
    fi
    sudo rm -rf /opt/madora/assets.new /opt/madora/madora-ui.new
    echo "No se pudo instalar la actualización; se iniciará la versión anterior."
    sleep 3
fi

cd /opt/madora
exec ./madora-ui
EOF
sudo chmod +x "$ES_SH"

echo "Madora UI activado! Configurando arranque limpio de Madora..."
if [ -f /boot/boot.ini ]; then
    [ -f /boot/boot.ini.madora.bak ] || sudo cp /boot/boot.ini /boot/boot.ini.madora.bak 2>/dev/null || true
    sudo sed -i 's/ splash / /g; s/ splash"/"/g' /boot/boot.ini 2>/dev/null || true
fi
sudo systemctl mask plymouth-start.service plymouth-read-write.service plymouth-quit.service plymouth-quit-wait.service 2>/dev/null || true
sudo truncate -s 0 /etc/motd 2>/dev/null || true
sudo sed -i '/Welcome to dArkOS/d;/Welcome to ArkOS/d' /etc/issue /etc/issue.net /home/ark/.bashrc /etc/profile 2>/dev/null || true
sleep 2
sudo systemctl reboot

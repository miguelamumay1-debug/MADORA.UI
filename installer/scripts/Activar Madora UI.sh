#!/bin/bash
# Activar Madora UI en dArkOS / ArkOS (RK3326)
# Copiar este script en EASYROMS/tools/ y ejecutarlo desde Options -> Tools

ROMS_DIR="/roms"
if [ ! -d "$ROMS_DIR/madora" ] && [ -d "/roms2/madora" ]; then
    ROMS_DIR="/roms2"
fi

MADORA_SRC="$ROMS_DIR/madora"
OPT_DIR="/opt/madora"

if [ ! -f "$MADORA_SRC/madora-ui" ]; then
    echo "ERROR: No se encontro el binario ARM64 en $MADORA_SRC/madora-ui"
    echo "Compila el proyecto con GitHub Actions y copia madora-ui ahi."
    sleep 5
    exit 1
fi

sudo mkdir -p "$OPT_DIR"
sudo cp -r "$MADORA_SRC/"* "$OPT_DIR/"
sudo chmod +x "$OPT_DIR/madora-ui"

# Respaldar script de arranque de EmulationStation
if [ -f /usr/bin/emulationstation/emulationstation.sh ] && [ ! -f /usr/bin/emulationstation/emulationstation.sh.bak ]; then
    sudo cp /usr/bin/emulationstation/emulationstation.sh /usr/bin/emulationstation/emulationstation.sh.bak
fi

# Configurar arranque directo a Madora UI
cat << 'EOF' | sudo tee /usr/bin/emulationstation/emulationstation.sh > /dev/null
#!/bin/bash
cd /opt/madora
exec ./madora-ui
EOF
sudo chmod +x /usr/bin/emulationstation/emulationstation.sh

echo "Madora UI instalado correctamente! Reiniciando..."
sleep 2
sudo systemctl reboot

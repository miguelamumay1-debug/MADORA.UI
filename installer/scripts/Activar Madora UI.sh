#!/bin/bash
# Activar Madora UI en dArkOS / ArkOS (RK3326)
# Instala el wrapper auto-actualizable y auto-restaurable desde EASYROMS/madora

ROMS_DIR="/roms"
if [ ! -d "$ROMS_DIR/madora" ] && [ -d "/roms2/madora" ]; then
    ROMS_DIR="/roms2"
fi

MADORA_SRC="$ROMS_DIR/madora"
OPT_DIR="/opt/madora"

if [ ! -f "$MADORA_SRC/madora-ui" ]; then
    echo "ERROR: No se encontro $MADORA_SRC/madora-ui"
    sleep 4
    exit 1
fi

sudo mkdir -p "$OPT_DIR"
sudo cp -r "$MADORA_SRC/"* "$OPT_DIR/"
sudo chmod +x "$OPT_DIR/madora-ui"

# Respaldar script original de EmulationStation una sola vez
if [ -f /usr/bin/emulationstation/emulationstation.sh ] && [ ! -f /usr/bin/emulationstation/emulationstation.sh.bak ]; then
    sudo cp /usr/bin/emulationstation/emulationstation.sh /usr/bin/emulationstation/emulationstation.sh.bak
fi

# Instalar wrapper inteligente (auto-actualiza desde EASYROMS y auto-restaura ES si existe restore_es.flag)
cat << 'EOF' | sudo tee /usr/bin/emulationstation/emulationstation.sh > /dev/null
#!/bin/bash
ROMS_DIR="/roms"
[ ! -d "$ROMS_DIR/madora" ] && [ -d "/roms2/madora" ] && ROMS_DIR="/roms2"
MADORA_SRC="$ROMS_DIR/madora"

# Si el instalador de Windows dejo restore_es.flag, restaurar EmulationStation automaticamente
if [ -f "$MADORA_SRC/restore_es.flag" ] && [ -f /usr/bin/emulationstation/emulationstation.sh.bak ]; then
    rm -f "$MADORA_SRC/restore_es.flag"
    sudo cp /usr/bin/emulationstation/emulationstation.sh.bak /usr/bin/emulationstation/emulationstation.sh
    sudo chmod +x /usr/bin/emulationstation/emulationstation.sh
    exec /usr/bin/emulationstation/emulationstation.sh "$@"
fi

# Auto-actualizar binario y assets si hay version nueva en EASYROMS/madora
if [ -f "$MADORA_SRC/update.flag" ] && [ -f "$MADORA_SRC/madora-ui" ]; then
    sudo mkdir -p /opt/madora
    sudo cp -r "$MADORA_SRC/"* /opt/madora/
    sudo chmod +x /opt/madora/madora-ui
    rm -f "$MADORA_SRC/update.flag"
fi

cd /opt/madora
exec ./madora-ui
EOF
sudo chmod +x /usr/bin/emulationstation/emulationstation.sh

echo "Madora UI activado! Reiniciando..."
sleep 2
sudo systemctl reboot

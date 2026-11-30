#!/bin/bash
# Restaurar EmulationStation original en dArkOS / ArkOS

if [ -f /usr/bin/emulationstation/emulationstation.sh.bak ]; then
    sudo cp /usr/bin/emulationstation/emulationstation.sh.bak /usr/bin/emulationstation/emulationstation.sh
    sudo chmod +x /usr/bin/emulationstation/emulationstation.sh
    echo "EmulationStation restaurado! Reiniciando..."
    sleep 2
    sudo systemctl reboot
else
    echo "No se encontro respaldo (.bak) de EmulationStation."
    sleep 4
fi

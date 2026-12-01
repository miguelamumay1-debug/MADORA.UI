#!/bin/bash
# PORTMASTER: aroa.zip, ArOa.sh

XDG_DATA_HOME=${XDG_DATA_HOME:-$HOME/.local/share}
if [ -d "/opt/system/Tools/PortMaster/" ]; then
  controlfolder="/opt/system/Tools/PortMaster"
elif [ -d "/opt/tools/PortMaster/" ]; then
  controlfolder="/opt/tools/PortMaster"
elif [ -d "$XDG_DATA_HOME/PortMaster/" ]; then
  controlfolder="$XDG_DATA_HOME/PortMaster"
else
  controlfolder="/roms/ports/PortMaster"
fi
source $controlfolder/control.txt
[ -f "${controlfolder}/mod_${CFW_NAME}.txt" ] && source "${controlfolder}/mod_${CFW_NAME}.txt"
get_controls

GAMEDIR=/$directory/ports/aroa
runtime="sbc_4_3_rcv12"
pck_filename="ArOa.pck"
gptk_filename="aroa.gptk"

> "$GAMEDIR/log.txt" && exec > >(tee "$GAMEDIR/log.txt") 2>&1

if [[ "$CFW_NAME" = "ROCKNIX" ]]; then
	GODOT_OPTS=${GODOT_OPTS//-f/}
    if ! glxinfo | grep "OpenGL version string"; then
		pck_filename="ArOaLibmaliWarning.pck"
    fi
fi

export CFW_NAME
export DEVICE_NAME
CONFDIR="$GAMEDIR/conf/"
$ESUDO mkdir -p "${CONFDIR}"
sh "${GAMEDIR}/runtime/setup_batocera_override" "${GAMEDIR}/runtime"

USE_AROA_VOL_TCP_SERVER="0"
AROA_CFW_NAME="NONE"
if [[ "$CFW_NAME" = "muOS" ]] || [[ "$CFW_NAME" = "knulli" ]] || [[ "$CFW_NAME" = "ROCKNIX" ]]; then
	AROA_CFW_NAME="${CFW_NAME}"
fi
export AROA_CFW_NAME
export USE_AROA_VOL_TCP_SERVER

export SYSFS_BL_BRIGHTNESS="$(find /sys/class/backlight/*/ -name brightness 2>/dev/null | head -n 1)"
export SYSFS_BL_COMMAND="$(find /sys/kernel/debug/dispdbg/ -name command 2>/dev/null | head -n 1)"
if [ -n "${SYSFS_BL_BRIGHTNESS}" ]; then
  export BL_TYPE="TYPE2"
  export SYSFS_BL_POWER="$(find /sys/class/backlight/*/ -name bl_power )"
  export SYSFS_BL_MAX="$(find /sys/class/backlight/*/ -name max_brightness 2>/dev/null | head -n 1)"
elif [ -n "${SYSFS_BL_COMMAND}" ]; then
  export BL_TYPE="TYPE1"
  export SYSFS_BL_NAME="$(find /sys/kernel/debug/dispdbg/ -name name 2>/dev/null | head -n 1)"
  export SYSFS_BL_PARAM="$(find /sys/kernel/debug/dispdbg/ -name param 2>/dev/null | head -n 1)"
  export SYSFS_BL_START="$(find /sys/kernel/debug/dispdbg/ -name start 2>/dev/null | head -n 1)"
  export BL_COMMAND="setbl"
  export BL_NAME="lcd0"
else
  export BL_TYPE="UNKNOWN"
fi

DEFAULT_GET_BRIGHTNESS_PATH="${GAMEDIR}/runtime/brightness/default/get_brightness"
DEFAULT_SET_BRIGHTNESS_PATH="${GAMEDIR}/runtime/brightness/default/set_brightness"
export AROA_GET_BRIGHTNESS_PATH="$DEFAULT_GET_BRIGHTNESS_PATH"
export AROA_SET_BRIGHTNESS_PATH="$DEFAULT_SET_BRIGHTNESS_PATH"
export NO_BRIGHT_FADE_AVAILABLE=$([ "$BL_TYPE" = "UNKNOWN" ] && echo 1 || echo 0)
export HIDE_MOUSE="true"

cd $GAMEDIR
export XDG_DATA_HOME="$CONFDIR"
export SDL_GAMECONTROLLERCONFIG="$sdl_controllerconfig"
export AROA_BINARIES_DIR="$GAMEDIR/runtime"

$GPTOKEYB "$GAMEDIR/runtime/$runtime" -c "$GAMEDIR/$gptk_filename" &
sleep 0.6
pm_platform_helper "$GAMEDIR/runtime/$runtime"

LD_LIBRARY_PATH="$GAMEDIR/runtime/ffmpeg:$LD_LIBRARY_PATH" "$GAMEDIR/runtime/$runtime" $GODOT_OPTS --main-pack "gamedata/$pck_filename"

pm_finish

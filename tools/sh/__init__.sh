#!/bin/bash

if [[ $GTRPAL_INITIALIZED -eq 1 ]]; then
    echo "WARNING: GTRPAL is already initialized"
fi

sleep .1

SCOPE_DEPTH=0
export SCOPE_DEPTH

ENTRY_SCRIPT="${BASH_SOURCE[1]}"
ENTRY_CMD=$(basename "$ENTRY_SCRIPT")
export ENTRY_SCRIPT
export ENTRY_CMD


echo sourcing "$GTRPAL_DIR"/tools/sh/util.sh
source "$GTRPAL_DIR"/tools/sh/util.sh
CWD="$(cwd)"

log BEGIN_GTRPAL_"$ENTRY_CMD" | tr '[:lower:]' '[:upper:]'

log "[initializing GTRPAL environment]"
log "    CWD: $CWD"
log "    ENTRY_SCRIPT: $ENTRY_SCRIPT"
log "    ENTRY_CMD: $ENTRY_CMD"
log "    ARGS: $*"

# shellcheck source=/dev/null

envar GTRPAL_DIR "$HOME/src/gtrpal"
envar GTRPAL_TOOLS_DIR "$GTRPAL_DIR/tools"

chmod +x "$GTRPAL_TOOLS_DIR"/sh/*.sh

envar GTRPAL_BUILD_DIR "$GTRPAL_DIR/build"
envar GTRPAL_PRESET "$(hostname -f)"

log "using preset $GTRPAL_PRESET"

# TODO: move to port scripts
if [[ "$GTRPAL_PRESET" == "t3" || "$GTRPAL_PRESET" == "xps" ]]; then
    export GTRPAL_OPENOCD_INTERFACE="interface/cmsis-dap.cfg"
    export GTRPAL_OPENOCD_POST_ARGS="-c adapter speed 5000"
elif [[ "$GTRPAL_PRESET" == "argon" ]]; then
    export GTRPAL_OPENOCD_INTERFACE="interface/raspberrypi-swd.cfg"
elif [[ "$GTRPAL_PRESET" == "cinco" ]]; then
    export GTRPAL_OPENOCD_INTERFACE="interface/raspberrypi5-swd.cfg"
else
    error "ERROR: unknown preset $GTRPAL_PRESET"
fi

load_env "$GTRPAL_DIR"

# envar HAL_BOARD "$(< "$GTRPAL_DIR"/CMakePresets.json jq '.configurePresets[] | select(.name=="'"$GTRPAL_PRESET"'") | .cacheVariables.HAL_BOARD')"

if [[ -z "$T3_PORT" ]]; then
    if [[ -z "$HAL_BOARD" ]]; then
        error "HAL_BOARD not set"
        exit 1
    else
        IFS='_' read -r -a HAL_BOARD <<< "$HAL_BOARD"
        envar T3_PORT "${HAL_BOARD[0]//\"/}"
    fi
fi
envar T3_PORT_DIR "$GTRPAL_DIR/src/ports/$T3_PORT"

# source_port_file init

venv_activate "$GTRPAL_DIR/.venv"

GTRPAL_INITIALIZED=1
export GTRPAL_INITIALIZED

log "__init__.sh finished"
# fi
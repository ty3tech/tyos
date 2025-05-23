#!/bin/bash

source "$HOME/.bashrc" 2>/dev/null

if [[ $TYOS_INITIALIZED -eq 1 ]]; then
    echo "WARNING: TYOS is already initialized"
fi
if [[ -z "$TYOS_DIR" ]]; then
    echo "ERROR: TYOS_DIR is not set in the environment"
    echo "Please set TYOS_DIR to the root of the TYOS repository in your environment."
    TYOS_DIR="$HOME/src/t3/tyos"
    echo "Attempting to use default path: $TYOS_DIR..."
    if [[ ! -d "$TYOS_DIR" ]]; then
        echo "ERROR: TYOS_DIR does not exist: $TYOS_DIR"
        echo "Please set TYOS_DIR to the root of the TYOS repository in your environment."
        exit 1
    fi
    echo "TYOS_DIR set to $TYOS_DIR"
    echo "Please add the following line to your ~/.bashrc or ~/.bash_profile:"
    echo "export TYOS_DIR=$TYOS_DIR"
    echo "Then run 'source ~/.bashrc' or 'source ~/.bash_profile' to apply the changes."
    export TYOS_DIR
else
    echo "TYOS_DIR=$TYOS_DIR"
fi

export TYOS_TOOLS_DIR="$TYOS_DIR/tools"
export TYOS_BUILD_DIR="$TYOS_DIR/build"
export TYOS_BIN_FILE="$TYOS_BUILD_DIR/src/tyos.elf"


sleep .1

SCOPE_DEPTH=0
export SCOPE_DEPTH

ENTRY_SCRIPT="${BASH_SOURCE[1]}"
ENTRY_CMD=$(basename "$ENTRY_SCRIPT")
export ENTRY_SCRIPT
export ENTRY_CMD

start_cwd="$(realpath .)"

echo sourcing "$TYOS_TOOLS_DIR/sh/util.sh"
source "$TYOS_TOOLS_DIR/sh/util.sh"
CWD="$(cwd)"

log BEGIN_TYOS_"$ENTRY_CMD" | tr '[:lower:]' '[:upper:]'

log "[initializing TYOS environment]"
log "    START_CWD: $start_cwd"
log "    CWD: $CWD"
log "    ENTRY_SCRIPT: $ENTRY_SCRIPT"
log "    ENTRY_CMD: $ENTRY_CMD"
log "    ARGS: $*"

chmod +x "$TYOS_TOOLS_DIR"/sh/*.sh

if [[ -z "$TYOS_PRESET" ]]; then
    log "TYOS_PRESET not set, using default: $(hostname -f)"
    envar TYOS_PRESET "$(hostname -f)"
else
    info "TYOS_PRESET=$TYOS_PRESET"
fi

log "using preset $TYOS_PRESET"

# TODO: move to port scripts
if [[ "$TYOS_PRESET" == "t3" || "$TYOS_PRESET" == "xps" ]]; then
    export TYOS_OPENOCD_INTERFACE="interface/cmsis-dap.cfg"
    export TYOS_OPENOCD_POST_ARGS="-c adapter speed 5000"
elif [[ "$TYOS_PRESET" == "argon" ]]; then
    export TYOS_OPENOCD_INTERFACE="interface/raspberrypi-swd.cfg"
elif [[ "$TYOS_PRESET" == "cinco" ]]; then
    export TYOS_OPENOCD_INTERFACE="interface/raspberrypi5-swd.cfg"
else
    error "ERROR: unknown preset $TYOS_PRESET"
fi

load_env "$TYOS_DIR"

# envar HAL_BOARD "$(< "$TYOS_DIR"/CMakePresets.json jq '.configurePresets[] | select(.name=="'"$TYOS_PRESET"'") | .cacheVariables.HAL_BOARD')"

if [[ -z "$T3_PORT" ]]; then
    if [[ -z "$HAL_BOARD" ]]; then
        error "HAL_BOARD not set"
        # exit 1
        return 1
    else
        IFS='_' read -r -a HAL_BOARD <<< "$HAL_BOARD"
        envar T3_PORT "${HAL_BOARD[0]//\"/}"
    fi
fi
envar T3_PORT_DIR "$TYOS_DIR/src/ports/$T3_PORT"

# source_port_file init

if ! venv_activate -udn "$TYOS_DIR"; then
    error "failed to activate python venv"
    # exit 1
    # return 1
fi

TYOS_INITIALIZED=1
export TYOS_INITIALIZED

tcd "$start_cwd"

log "__init__.sh finished"
# fi
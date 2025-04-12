#!/bin/bash

if [[ $GTRPAL_INITIALIZED -eq 1 ]]; then
    echo "WARNING: GTRPAL is already initialized"
fi
if [[ -z "$GTRPAL_DIR" ]]; then
    echo "ERROR: GTRPAL_DIR is not set in the environment"
    echo "Please set GTRPAL_DIR to the root of the GTRPAL repository in your environment."
    GTRPAL_DIR="$HOME/src/t3/gtrpal"
    echo "Attempting to use default path: $GTRPAL_DIR..."
    if [[ ! -d "$GTRPAL_DIR" ]]; then
        echo "ERROR: GTRPAL_DIR does not exist: $GTRPAL_DIR"
        echo "Please set GTRPAL_DIR to the root of the GTRPAL repository in your environment."
        exit 1
    fi
    echo "GTRPAL_DIR set to $GTRPAL_DIR"
    echo "Please add the following line to your ~/.bashrc or ~/.bash_profile:"
    echo "export GTRPAL_DIR=$GTRPAL_DIR"
    echo "Then run 'source ~/.bashrc' or 'source ~/.bash_profile' to apply the changes."
    export GTRPAL_DIR
fi

# shellcheck source=/dev/null
if [[ -z "$GTRPAL_TOOLS_DIR" ]]; then
    log "GTRPAL_TOOLS_DIR not set, using default: $GTRPAL_DIR/tools"
    GTRPAL_TOOLS_DIR="$GTRPAL_DIR/tools"
    export GTRPAL_TOOLS_DIR
    echo "Please add the following line to your ~/.bashrc or ~/.bash_profile:"
    echo "export GTRPAL_TOOLS_DIR=$GTRPAL_TOOLS_DIR"
    echo "Then run 'source ~/.bashrc' or 'source ~/.bash_profile' to apply the changes."
else
    info "GTRPAL_TOOLS_DIR=$GTRPAL_TOOLS_DIR"
fi

sleep .1

SCOPE_DEPTH=0
export SCOPE_DEPTH

ENTRY_SCRIPT="${BASH_SOURCE[1]}"
ENTRY_CMD=$(basename "$ENTRY_SCRIPT")
export ENTRY_SCRIPT
export ENTRY_CMD

echo "GTRPAL_DIR=$GTRPAL_DIR"
echo sourcing "$GTRPAL_DIR"/tools/sh/util.sh
source "$GTRPAL_DIR"/tools/sh/utils/util.sh
CWD="$(cwd)"

log BEGIN_GTRPAL_"$ENTRY_CMD" | tr '[:lower:]' '[:upper:]'

log "[initializing GTRPAL environment]"
log "    CWD: $CWD"
log "    ENTRY_SCRIPT: $ENTRY_SCRIPT"
log "    ENTRY_CMD: $ENTRY_CMD"
log "    ARGS: $*"

chmod +x "$GTRPAL_TOOLS_DIR"/sh/*.sh

if [[ -z "$GTRPAL_BUILD_DIR" ]]; then
    log "GTRPAL_BUILD_DIR not set, using default: $GTRPAL_DIR/build"
    envar GTRPAL_BUILD_DIR "$GTRPAL_DIR/build"
else
    info "GTRPAL_BUILD_DIR=$GTRPAL_BUILD_DIR"
fi
if [[ -z "$GTRPAL_PRESET" ]]; then
    log "GTRPAL_PRESET not set, using default: $(hostname -f)"
    envar GTRPAL_PRESET "$(hostname -f)"
else
    info "GTRPAL_PRESET=$GTRPAL_PRESET"
fi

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

if ! venv_activate -ud "$T3_DIR"; then
    error "failed to activate python venv"
    exit 1
fi

GTRPAL_INITIALIZED=1
export GTRPAL_INITIALIZED

log "__init__.sh finished"
# fi
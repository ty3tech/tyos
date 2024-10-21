#!/bin/bash

if [[ -z "$GTRPAL_INITIALIZED" ]]; then

    CWD="$(dirname "${BASH_SOURCE[0]}")"
    echo "initializing GTRPAL environment from CDW $CWD..."
    # shellcheck source=/dev/null


    if [[ -z "$GTRPAL_DIR" ]]; then
        echo "creating default GTRPAL_DIR at $HOME/src/gtrpal"
        GTRPAL_DIR="$HOME/src/gtrpal"
        export GTRPAL_DIR
    fi

    if [[ -z "$GTRPAL_TOOLS_DIR" ]]; then
        echo "creating default GTRPAL_TOOLS at $GTRPAL_DIR/tools"
        GTRPAL_TOOLS_DIR="$GTRPAL_DIR/tools"
        export GTRPAL_TOOLS_DIR
    fi
    
    chmod +x "$GTRPAL_TOOLS_DIR"/*.sh
    echo sourcing "$GTRPAL_TOOLS_DIR"/sh/util.sh
    source "$GTRPAL_TOOLS_DIR"/sh/util.sh

    if [[ -z "$GTRPAL_BUILD_DIR" ]]; then
        envar GTRPAL_BUILD_DIR "$GTRPAL_DIR/build"
        # GTRPAL_TOOLS="$GTRPAL_DIR/tools"
        # export GTRPAL_TOOLS
    fi

    if [[ -z "$GTRPAL_PRESET" ]]; then
        envar GTRPAL_PRESET "$(hostname -f)"
        # GTRPAL_PRESET=$(hostname -f)
        # export GTRPAL_PRESET
    fi

    echo "using preset $GTRPAL_PRESET"

    if [[ "$GTRPAL_PRESET" == "t3" ]]; then
        export GTRPAL_OPENOCD_INTERFACE="interface/cmsis-dap.cfg"
        export GTRPAL_OPENOCD_POST_ARGS="-c adapter speed 5000"
    elif [[ "$GTRPAL_PRESET" == "argon" ]]; then
        export GTRPAL_OPENOCD_INTERFACE="interface/raspberrypi-swd.cfg"
    elif [[ "$GTRPAL_PRESET" == "cinco" ]]; then
        export GTRPAL_OPENOCD_INTERFACE="interface/raspberrypi5-swd.cfg"
    else
        error "ERROR: unknown preset $GTRPAL_PRESET"
    fi


    # eval "$(ssh-agent -s)"
    # ssh-add

    HAL_BOARD=$(< "$GTRPAL_DIR"/CMakePresets.json jq '.configurePresets[] | select(.name=="'"$GTRPAL_PRESET"'") | .cacheVariables.HAL_BOARD')
    echo "HAL_BOARD=$HAL_BOARD"

    IFS='_' read -r -a HAL_BOARD <<< "$HAL_BOARD"
    PORT=${HAL_BOARD[0]//\"/}
    echo "PORT=$PORT"


    export GTRPAL_INITIALIZED=1
    # export PATH="$GTRPAL_TOOLS:$IDF_PATH:$IDF_PYTHON_BIN_PATH:$PATH"
    # export PATH="$GTRPAL_TOOLS:$IDF_PATH:$PATH"

fi
#!/bin/bash

if [[ -z "$GTRPAL_INITIALIZED" ]]; then

    echo "initializing GTRPAL environment..."
    CWD="$(dirname "${BASH_SOURCE[0]}")"
    # shellcheck source=/dev/null
    source "$CWD/util.sh"

    if [[ -z "$GTRPAL_DIR" ]]; then
        echo "creating default GTRPAL_DIR at $HOME/src/gtrpal"
        export GTRPAL_DIR="$HOME/src/gtrpal"
    fi

    if [[ -z "$GTRPAL_TOOLS" ]]; then
        echo "creating default GTRPAL_TOOLS at $GTRPAL_DIR/tools"
        export GTRPAL_TOOLS="$GTRPAL_DIR/tools"
    fi

    if [[ -z "$GTRPAL_PRESET" ]]; then
        GTRPAL_PRESET=$(hostname -f)
        export GTRPAL_PRESET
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

    chmod +x "$GTRPAL_TOOLS"/*.sh

    # eval "$(ssh-agent -s)"
    # ssh-add

    "$IDF_PATH/install.sh"
    source "$IDF_PATH/export.sh"

    export GTRPAL_INITIALIZED=1
    # export PATH="$GTRPAL_TOOLS:$IDF_PATH:$IDF_PYTHON_BIN_PATH:$PATH"
    export PATH="$GTRPAL_TOOLS:$IDF_PATH:$PATH"

    export HAL_BOARD="esp32_s3_wroom_1_N16R8"
fi
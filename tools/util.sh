#!/bin/bash

error() {
    if [[ -z "$1" ]]; then
        echo "ERROR: unexpected error occured with no information"
        exit 2
    else
        echo "$1"
        exit 1
    fi
}

tcd() {
    cd "$1" || error "cannot cd to dir: $1, it does not exist"
}

if [[ -z "$GTRPAL_DIR" ]]; then
    echo "creating default GTRPAL_DIR at ~/src/gtrpal"
    export GTRPAL_DIR=~/src/gtrpal
fi

if [[ -z "$GTRPAL_TOOLS" ]]; then
    echo "creating default GTRPAL_TOOLS at $GTRPAL_DIR/tools"
    export GTRPAL_TOOLS="$GTRPAL_DIR/tools"
fi

asd=$(hostname -f)
echo "HOSTNAME: $asd"

if [[ -z "$GTRPAL_PRESET" ]]; then
    export GTRPAL_PRESET=$(hostname -f)
    error "ERROR: env var GTRPAL_PRESET is not set\n"
fi

echo "using preset $GTRPAL_PRESET"

if [[ "$GTRPAL_PRESET" == "pico1" ]]; then
    export GTRPAL_OPENOCD_INTERFACE="interface/cmsis-dap.cfg"
    export GTRPAL_OPENOCD_POST_ARGS="-c adapter speed 5000"
elif [[ "$GTRPAL_PRESET" == "pico2" ]]; then
    export GTRPAL_OPENOCD_INTERFACE="interface/raspberrypi-swd.cfg"
    # export GTRPAL_OPENOCD_POST_ARGS=""
else
    error "ERROR: unknown preset $GTRPAL_PRESET"
fi
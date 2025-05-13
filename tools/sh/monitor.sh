#!/bin/bash

clear

source "$TYOS_DIR/tools/sh/__init__.sh"


if [[ -z "$COMM_PORT" ]]; then
    log "COMM_PORT is not set, attempting to determine it from TYOS_PRESET"
    if [[ -z "$TYOS_PRESET" ]]; then
        error "ERROR: env var TYOS_PRESET is not set"
    elif [[ "$TYOS_PRESET" == "t3" ]]; then
        if [[ "$T3_PORT" == "esp32" ]]; then
            COMM_PORT=ttyACM1
        else
            COMM_PORT=ttyACM0
        fi
    elif [[ "$TYOS_PRESET" == "argon" ]]; then
        COMM_PORT=serial0
    elif [[ "$TYOS_PRESET" == "cinco" ]]; then
        COMM_PORT=ttyACM0
        # COMM_PORT=ttyAMA0
    else
        error "ERROR: unknown TYOS_PRESET: $TYOS_PRESET"
    fi
fi

echo "connecting to $T3_PORT serial port: /dev/$COMM_PORT..."

if [[ "$T3_PORT" == "esp32" ]]; then
    import_port_script monitor
elif [[ "$T3_PORT" == "rp2" ]]; then
    # minicom -b 115200 -w -o -D /dev/$COMM_PORT
    import_port_script monitor
else
    error "ERROR: unknown PORT: $T3_PORT"
fi

# minicom -b 115200 -w -o -D /dev/serial0
# minicom -b 115200 -w -o -D /dev/ttyACM0
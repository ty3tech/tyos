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

if [[ -z "$GTRPAL_PRESET" ]]; then
    error "ERROR: env var GTRPAL_PRESET is not set"
elif [[ "$GTRPAL_PRESET" == "t3" ]]; then
    COMM_PORT=ttyACM0
elif [[ "$GTRPAL_PRESET" == "argon" ]]; then
    COMM_PORT=serial0
elif [[ "$GTRPAL_PRESET" == "cinco" ]]; then
    COMM_PORT=ttyACM0
    # COMM_PORT=ttyAMA0
else
    error "ERROR: unknown GTRPAL_PRESET: $GTRPAL_PRESET"
fi

echo "connecting to serial port: /dev/$COMM_PORT..."
minicom -b 115200 -w -o -D /dev/$COMM_PORT
# minicom -b 115200 -w -o -D /dev/serial0
# minicom -b 115200 -w -o -D /dev/ttyACM0
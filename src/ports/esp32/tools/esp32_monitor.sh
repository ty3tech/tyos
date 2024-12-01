#!/bin/bash

begin_cmd
import_port_script init

if [[ -z "$GTRPAL_PRESET" ]]; then
    error "ERROR: env var GTRPAL_PRESET is not set"
elif [[ "$GTRPAL_PRESET" == "t3" ]]; then
    COMM_PORT=ttyACM1
elif [[ "$GTRPAL_PRESET" == "argon" ]]; then
    COMM_PORT=serial0
elif [[ "$GTRPAL_PRESET" == "cinco" ]]; then
    COMM_PORT=ttyACM0
    # COMM_PORT=ttyAMA0
else
    error "ERROR: unknown GTRPAL_PRESET: $GTRPAL_PRESET"
fi

tcd "$GTRPAL_DIR"

if [[ -z "$ESPPORT" ]]; then
    echo "env var ESPPORT is not set, using COMM_PORT $COMM_PORT"
    idf.py -p "$COMM_PORT" monitor
else
    echo "starting esp-idf monitor on port $ESPPORT..."
    idf.py monitor
fi

# minicom -b 115200 -w -o -D /dev/serial0
# minicom -b 115200 -w -o -D /dev/ttyACM0

end_cmd
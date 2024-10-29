#!/bin/bash

CMD=$1
ARGS=("$@")
unset "ARGS[0]"

TOOL=$GTRPAL_DIR/tools/sh/$CMD.sh

if [[ -e $TOOL ]]; then
    echo "running cmd $CMD"
    "$TOOL" "${ARGS[@]}"
else
    [[ $CMD =~ ([^_]*) ]]
    PORT="${BASH_REMATCH[0]}"
    PORT_TOOL=$GTRPAL_DIR/src/ports/$PORT/tools/$CMD.sh

    if [[ -e $PORT_TOOL ]]; then
        echo "running port cmd $PORT_TOOL"

        "$PORT_TOOL" "${ARGS[@]}"
    else
        echo "unknown cmd: $CMD"
        echo "cound not find tool script at $TOOL"
        echo "cound not find port script at $PORT_TOOL"
        exit 2
    fi
fi

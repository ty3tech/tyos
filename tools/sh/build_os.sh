#!/usr/bin/bash
clear
source "$GTRPAL_DIR/tools/sh/__init__.sh"
begin_cmd

log "BUILD_TARGET: T3_OS"

if [[ ! -e $GTRPAL_BUILD_DIR/gtrpal/CMakeCache.txt ]]; then
    log "configuring gtrpal"
    run cmake --preset="$GTRPAL_PRESET" -S"$GTRPAL_DIR" -B"$GTRPAL_DIR"/build/gtrpal
fi

log "building gtrpal"
run /usr/bin/cmake --build /home/tye/src/gtrpal/build/gtrpal --parallel 30 --target gtrpal --

if [[ $EXIT_CODE -ne 0 ]]; then
    error "os build failed"
    envar EXIT_CODE 1
fi

end_cmd

return "$EXIT_CODE"

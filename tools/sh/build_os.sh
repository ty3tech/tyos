#!/usr/bin/bash
clear
source "$GTRPAL_DIR/tools/sh/__init__.sh"
begin_cmd

log "BUILD_TARGET: T3_OS"

if [[ ! -e $GTRPAL_BUILD_DIR/CMakeCache.txt ]]; then
    log "configuring gtrpal"
    # run cmake --preset="$GTRPAL_PRESET" -S"$GTRPAL_DIR" -B"$GTRPAL_BUILD_DIR"
    result=$(run cmake -S"$GTRPAL_DIR" -B"$GTRPAL_BUILD_DIR")
fi

log "building gtrpal, using build_dir: $GTRPAL_BUILD_DIR"
result=$(run /usr/bin/cmake --build "$GTRPAL_BUILD_DIR" --parallel 20 --target gtrpal --)
info "cmake build result:"
log "$result"

parse_build_output "$result"

if [[ $EXIT_CODE -ne 0 ]]; then
    error "os build failed"
    envar EXIT_CODE 1
fi

end_cmd

return "$EXIT_CODE"

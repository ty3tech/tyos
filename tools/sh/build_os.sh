#!/usr/bin/bash
clear
source "$TYOS_DIR/tools/sh/__init__.sh"
begin_cmd

log "BUILD_TARGET: T3_OS"

if [[ ! -e $TYOS_BUILD_DIR/CMakeCache.txt ]]; then
    log "configuring tyos"
    # run cmake --preset="$TYOS_PRESET" -S"$TYOS_DIR" -B"$TYOS_BUILD_DIR"
    result=$(run cmake -S"$TYOS_DIR" -B"$TYOS_BUILD_DIR")
fi

log "building tyos, using build_dir: $TYOS_BUILD_DIR"
result=$(run /usr/bin/cmake --build "$TYOS_BUILD_DIR" --parallel 20 --target tyos --)
info "cmake build result:"
log "$result"

result=$(parse_build_output --cli "$result")
info "parse_build_output result:"
log "$result"

if [[ "$result" =~ "MEMORY USAGE CHANGED, A REBUILD IS REQUIRED" ]]; then
    info "rebuilding to re-calculate memory usage"
    result=$(run /usr/bin/cmake --build "$TYOS_BUILD_DIR" --parallel 20 --target tyos --)
    info "cmake rebuild result:"
    log "$result"

    if [[ "$result" =~ "MEMORY USAGE CHANGED, A REBUILD IS REQUIRED" ]]; then
        error "rebuild failed, memory usage changed again"
        envar EXIT_CODE 1
    else
        info "rebuild succeeded"
        envar EXIT_CODE 0
    fi
else
    info "os build succeeded, no rebuild required"
    envar EXIT_CODE 0
fi

if [[ $EXIT_CODE -ne 0 ]]; then
    error "os build failed"
    envar EXIT_CODE 1
fi

end_cmd

return "$EXIT_CODE"

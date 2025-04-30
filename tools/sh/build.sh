#!/bin/bash
clear
source "$GTRPAL_DIR/tools/sh/__init__.sh"
begin_cmd

# log "ARGS: $*"
LAST_ARG="${!#}"
BUILD_TARGET="$LAST_ARG"

log "BUILD_TARGET: $BUILD_TARGET"

build_t3() {
    if [[ ! -e "$GTRPAL_BUILD_DIR/CMakeCache.txt" ]]; then
        log "configuring gtrpal"
        run cmake --preset="$GTRPAL_PRESET" -S"$GTRPAL_DIR" -B"$GTRPAL_BUILD_DIR"
    fi

    log "building gtrpal, using build_dir: $GTRPAL_BUILD_DIR"
    result=$(run /usr/bin/cmake -v --build "$GTRPAL_BUILD_DIR" --parallel 30 --target gtrpal --)
    log "cmake build result: $result"
    # log CAPTURE_RESULT="$result"
    
    # matches=(".*gmake.*Error (\d+)")
    
    # for match in "${matches[@]}"; do
    #     log "checking for error: $match"
    #     if [[ "$result" =~ "$match" ]]; then
    #         error "t3 build failed"
    #         envar EXIT_CODE 1
    #         break
    #     fi
    # done
    
    # check_for_errors "/^gmake.*Error (\d+)/m"
}


build_port() {
    log "building port $T3_PORT"
    import_port_script build
    log "import_port_script build EXIT_CODE: $EXIT_CODE"
}

build_all() {
    log "building all targets"
    build_t3
    build_port
}

if [[ $BUILD_TARGET ]]; then
    if [[ $BUILD_TARGET == t3 ]]; then
        build_t3
    elif [[ $BUILD_TARGET == port ]]; then
        build_port
    else
        warn "unknown BUILD_TARGET: $BUILD_TARGET"
        build_all
    fi
else
    log "no BUILD_TARGET specified, building all"
    build_all
fi


end_cmd

return "$EXIT_CODE"

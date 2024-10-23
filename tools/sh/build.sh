#!/bin/bash
clear

source "$GTRPAL_DIR/tools/sh/__init__.sh"

# log "ARGS: $*"
LAST_ARG="${!#}"
BUILD_TARGET="$LAST_ARG"

log "BUILD_TARGET: $BUILD_TARGET"

build_t3() {
    if [[ ! -e $GTRPAL_BUILD_DIR/gtrpal/CMakeCache.txt ]]; then
        log "configuring gtrpal"
        run cmake --preset="$GTRPAL_PRESET" -S"$GTRPAL_DIR" -B"$GTRPAL_DIR"/build/gtrpal
    fi

    log "building gtrpal"
    run /usr/bin/cmake --build /home/tye/src/gtrpal/build/gtrpal --parallel 30 --target gtrpal --

    # tcd "$GTRPAL_BUILD_DIR"/gtrpal
    # make
}

build_port() {
    log "building port $T3_PORT"
    import_port_script build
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


log "END_BUILDING_GTRPAL"

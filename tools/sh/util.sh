#!/bin/bash

echo "loading utility functions"

SCOPE_CMD=$ENTRY_CMD
SCOPE_DEPTH=0

log() {
    for ((i = 1; i <= SCOPE_DEPTH; i++)); do
        echo -n "    "
    done

    echo "$*"
}

warn() {
    if [[ -z "$1" ]]; then
        log "WARNING: unexpected warning occured with no information"
    else
        log "WARNING: $1"
    fi
}

error() {
    if [[ -z "$1" ]]; then
        log "ERROR: unexpected error occured with no information"
        exit 2
    else
        log "$1"
        exit 1
    fi
}

tcd() {
    log "cd to $1"
    cd "$1" || error "cannot cd to dir: $1, it does not exist"
}

cwd() {
    CWD="$(dirname "${BASH_SOURCE[$SCOPE_DEPTH]}")"
    export CWD
    echo "$CWD"
}

envar() {
    if [[ -z "$1" ]]; then
        log "ERROR: env requires a variable name"
        exit 2
    fi
    if [[ -z "$2" ]]; then
        log "ERROR: env requires a value"
        exit 2
    fi
    # log "this prints to the terminal" > /dev/tty
    # log "exporting envar: $1=$2" >&2
    log "ENVAR: $1=$2"
    export "$1"="$2"
}

run() {
    log "RUNNING: $*"
    eval "$*"
}

import() {

    SCOPE_FILE="$1"
    SCOPE_DIR=$(dirname "$SCOPE_FILE")
    SCOPE_CMD=$(basename "$SCOPE_FILE")
    tcd "$SCOPE_DIR"
    CWD="$SCOPE_DIR"
    export CWD
    log "IMPORT: $SCOPE_FILE"
    SCOPE_DEPTH=$((SCOPE_DEPTH + 1))
    export SCOPE_CMD
    export SCOPE_DIR
    export SCOPE_FILE

    source "$*"
}

begin_cmd() {
    # SCOPE_DEPTH=$((SCOPE_DEPTH + 1))
    # SCOPE_CMD="$*"
    # export SCOPE_CMD
    # CWD=$(cwd)
    # export CWD
    log "BEGIN_CMD: $SCOPE_CMD at SCOPE_DEPTH $SCOPE_DEPTH"
    log "  [SCOPE_DEPTH]: $SCOPE_DEPTH"
    log "  [CWD]: $CWD"
    log "  [SCOPE_FILE]: $SCOPE_FILE"
    log "  [SCOPE_DIR]: $SCOPE_DIR"
}

end_cmd() {
    log "END_CMD: $SCOPE_CMD at SCOPE_DEPTH $SCOPE_DEPTH"
    SCOPE_DEPTH=$((SCOPE_DEPTH - 1))
}

get_port_file() {
    # TODO: check if extension was provided and only add it if not
    # echo instead of log so we don't get indentation
    echo "$GTRPAL_DIR"/src/ports/"$T3_PORT"/tools/"$T3_PORT"_"$1".sh
}

import_port_script() {
    PORT_FILE=$(get_port_file "$1")

    # log "running $T3_PORT $1 file $PORT_FILE"
    
    if [ -e "$PORT_FILE" ]; then
        # log "executing $T3_PORT $1 file $PORT_FILE"
        import "$PORT_FILE"
    else
        log "ERROR: $T3_PORT $1 file $PORT_FILE not found"
    fi
}
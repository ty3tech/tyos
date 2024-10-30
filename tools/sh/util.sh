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

get_args() {
    if [[ (-z "$1") || (-z "$2")]]; then
        error "get_args requires at least two arguments"
    else
        START=$(($1 + 2))
        END=$(($2 + 2))
        
        echo "START=$START, END=$END"
        
        ARGS=("${@:$START:$((END - START))}")
        
        export ARGS
        echo GET_ARGS RESULT: "${ARGS[@]}"
    fi
}

venv_deactivate () {
    if [[ -z "$VIRTUAL_ENV" ]]; then
        error "no venv is active"
    fi

    log "deactivating py venv $VIRTUAL_ENV"

    # Initialize the variables required by deactivate function
    _OLD_VIRTUAL_PS1="${PS1:-}"
    _OLD_VIRTUAL_PATH="$PATH"
    if [ -n "${PYTHONHOME:-}" ] ; then
        _OLD_VIRTUAL_PYTHONHOME="${PYTHONHOME:-}"
    fi

    # reset old environment variables
    if [ -n "${_OLD_VIRTUAL_PATH:-}" ] ; then
        PATH="${_OLD_VIRTUAL_PATH:-}"
        export PATH
        unset _OLD_VIRTUAL_PATH
    fi
    if [ -n "${_OLD_VIRTUAL_PYTHONHOME:-}" ] ; then
        PYTHONHOME="${_OLD_VIRTUAL_PYTHONHOME:-}"
        export PYTHONHOME
        unset _OLD_VIRTUAL_PYTHONHOME
    fi

    # Call hash to forget past commands. Without forgetting
    # past commands the $PATH changes we made may not be respected
    hash -r 2> /dev/null

    if [ -n "${_OLD_VIRTUAL_PS1:-}" ] ; then
        PS1="${_OLD_VIRTUAL_PS1:-}"
        export PS1
        unset _OLD_VIRTUAL_PS1
    fi

    unset VIRTUAL_ENV
    unset VIRTUAL_ENV_PROMPT

    log "venv deactivated $VIRTUAL_ENV"
    log "PATH=$PATH"
}

venv_activate () {
    if [[ -n "$VIRTUAL_ENV" ]]; then
        log "venv $VIRTUAL_ENV is already active, it must be deactivated before activating another"
        # if [ "${1:-}" = "deactivate" ] ; then
        #     venv_deactivate
        # else
        #     error "a venv is already active, it must be deactivated before activating another"
        # fi
    else
        log "activating py venv $GTRPAL_DIR/.venv"
        source "$GTRPAL_DIR"/.venv/bin/activate

        log "PATH=$PATH"
    fi
    
}
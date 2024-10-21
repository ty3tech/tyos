#!/bin/bash

echo "loading utility functions"

error() {
    if [[ -z "$1" ]]; then
        echo "ERROR: unexpected error occured with no information"
        exit 2
    else
        echo "$1"
        exit 1
    fi
}

tcd() {
    echo "cd to $1"
    cd "$1" || error "cannot cd to dir: $1, it does not exist"
}

cwd() {
    CWD="$(dirname "${BASH_SOURCE[0]}")"
    export CWD
}

envar() {
    if [[ -z "$1" ]]; then
        echo "ERROR: env requires a variable name"
        exit 2
    fi
    if [[ -z "$2" ]]; then
        echo "ERROR: env requires a value"
        exit 2
    fi
    # echo "this prints to the terminal" > /dev/tty
    # echo "exporting envar: $1=$2" >&2
    echo "exporting envar: $1=$2"
    export "$1"="$2"
}

import() {
    sourcing "$1"
    source "$1"
}

get_port_file() {
    echo "$GTRPAL_DIR"/src/ports/"$PORT"/"$PORT"_"$1".sh
    # echo "$PORT_BUILD_FILE"
}

run_port_file() {
    PORT_FILE=$(get_port_file "$1")
    
    if [ -f "$PORT_FILE" ]; then
        echo "executing $PORT $1 file $PORT_FILE"
        "$PORT_FILE"
    else
        echo "ERROR: $PORT $1 file $PORT_FILE not found"
    fi
}
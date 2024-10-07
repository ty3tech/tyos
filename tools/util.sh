#!/bin/bash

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
    cd "$1" || error "cannot cd to dir: $1, it does not exist"
}

cwd() {
    CWD="$(dirname "${BASH_SOURCE[0]}")"
    export CWD
}
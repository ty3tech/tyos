#!/usr/bin/bash

source "$TYOS_DIR"/tools/sh/__init__.sh

log "PY_CMD RUNNING CMD: $*"

cmd_name="$1"
shift

"$cmd_name" "$@"
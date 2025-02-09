#!/usr/bin/bash

source "$GTRPAL_DIR"/tools/sh/util.sh
source "$GTRPAL_DIR/.venv/bin/activate"

log "PY_CMD RUNNING CMD: $*"

cmd_name="$1"
shift

"$cmd_name" "$@"
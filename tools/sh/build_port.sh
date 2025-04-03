#!/bin/bash
clear
source "$GTRPAL_DIR/tools/sh/__init__.sh"
begin_cmd


log "building port $T3_PORT"
import_port_script build
log "import_port_script build EXIT_CODE: $EXIT_CODE"

if [[ $EXIT_CODE -ne 0 ]]; then
    error "port build failed"
    envar EXIT_CODE 1
fi

end_cmd

return "$EXIT_CODE"

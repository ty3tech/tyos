#!/bin/bash

clear
source "$GTRPAL_DIR/tools/sh/__init__.sh"
begin_cmd

log "removing/recreating build dir..."
tcd "$GTRPAL_DIR"
rm -rf ./build
mkdir build
log "clean finished"

# cd build
# echo "***************** EXECUTING CMAKE **********************"
# echo
# cmake ..
# cd ..

end_cmd
#!/bin/bash
clear

source "$GTRPAL_DIR/tools/sh/__init__.sh"

cmake --preset="$GTRPAL_PRESET" -S"$GTRPAL_DIR" -B"$GTRPAL_DIR"/build/gtrpal
tcd "$GTRPAL_BUILD_DIR"/gtrpal
echo "building gtrpal"
make

run_port_file build


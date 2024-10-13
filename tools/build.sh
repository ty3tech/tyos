#!/bin/bash
clear
source "$GTRPAL_DIR/tools/util.sh"

tcd "$GTRPAL_DIR/build"

echo "***************** EXECUTING CMAKE **********************"
cmake ..

echo "***************** EXECUTING MAKE **********************"
echo
make
cd ../..
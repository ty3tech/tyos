#!/bin/bash
source "$GTRPAL_DIR/tools/util.sh"

tcd "$GTRPAL_DIR/build/src"

echo "***************** EXECUTING MAKE **********************"
echo
make
cd ../..
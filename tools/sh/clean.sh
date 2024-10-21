#!/bin/bash
source "$GTRPAL_DIR/tools/util.sh"

echo "removing/recreating build dir..."
tcd "$GTRPAL_DIR"
rm -rf ./build
mkdir build
echo "finished"

# cd build
# echo "***************** EXECUTING CMAKE **********************"
# echo
# cmake ..
# cd ..

#!/bin/bash
clear

source "$GTRPAL_DIR/tools/sh/__init__.sh"

# PRESET=$(cat "$GTRPAL_DIR"/CMakePresets.json | jq '.configurePresets[] | select(.name=="$GTRPAL_PRESET")' | cat)
# echo "PRESET=$PRESET"
# HAL_BOARD=$("$PRESET" >> jq '.cacheVariables.HAL_BOARD')
# echo "$HAL_BOARD"

echo GTRPAL_PRESET=$GTRPAL_PRESET

# PRESET=$(< "$GTRPAL_DIR"/CMakePresets.json jq '.configurePresets[] | select(.name=="$GTRPAL_PRESET") | .cacheVariables.HAL_BOARD')
HAL_BOARD=$(< "$GTRPAL_DIR"/CMakePresets.json jq '.configurePresets[] | select(.name=="'"$GTRPAL_PRESET"'") | .cacheVariables.HAL_BOARD')
echo "HAL_BOARD=$HAL_BOARD"

IFS='_' read -r -a HAL_BOARD <<< "$HAL_BOARD"
PORT=${HAL_BOARD[0]//\"/}
echo "PORT=$PORT"

tcd "$GTRPAL_DIR"/src/ports/"$PORT"

./"$PORT"_build.sh

# tcd "$GTRPAL_DIR/build"

# echo "***************** EXECUTING CMAKE **********************"
# cmake ..

# echo "***************** EXECUTING MAKE **********************"
# echo
# make
# cd ../..
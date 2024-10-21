#!/bin/bash

ESP32_DIR="$GTRPAL_DIR/src/ports/esp32"
ESP32_SRC_DIR="$ESP32_DIR"/src
echo "ESP32_DIR=$ESP32_DIR"

source "$GTRPAL_DIR"/tools/sh/__init__.sh
source "$GTRPAL_DIR"/tools/sh/util.sh

ESP32_BUILD_DIR="$GTRPAL_BUILD_DIR" #/t3_esp32

tcd "$ESP32_DIR"
source setup_toolchain.sh

tcd "$ESP32_SRC_DIR"
idf.py -B $ESP32_BUILD_DIR build


# "$IDF_PATH"/install.sh
# source "$IDF_PATH"/export.sh



# cmake --preset="$GTRPAL_PRESET" -G Ninja -B"$ESP32_BUILD_DIR" -S"$ESP32_DIR" -DPYTHON_DEPS_CHECKED=1 -DPYTHON=/home/tye/src/gtrpal/src/ports/esp32/sdk_tools/python_env/idf5.3_py3.12_env/bin/python -DESP_PLATFORM=1 -DCCACHE_ENABLE=0

# tcd "$ESP32_BUILD_DIR"
# ninja

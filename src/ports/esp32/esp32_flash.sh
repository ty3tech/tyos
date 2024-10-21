#!/bin/bash

ESP32_DIR="$GTRPAL_DIR/src/ports/esp32"
ESP32_SRC_DIR="$ESP32_DIR"/src
echo "ESP32_DIR=$ESP32_DIR"

source "$GTRPAL_DIR"/tools/sh/__init__.sh
source "$GTRPAL_DIR"/tools/sh/util.sh

ESP32_BUILD_DIR="$GTRPAL_BUILD_DIR" #/t3_esp32

tcd "$ESP32_DIR"

tcd "$ESP32_SRC_DIR"
idf.py -B $ESP32_BUILD_DIR flash

# flash_esp32
# python src/ports/esp32/sdk_tools/python_env/bin/esptool.py --port /dev/ttyACM1
#!/bin/bash

if [[ $ESP32_INITIALIZED -eq 1 ]]; then
    warn "ESP32 is already initialized"
    return
fi

source "$TYOS_DIR/tools/sh/__init__.sh"

begin_cmd

# source "$TYOS_DIR/tools/sh/__init__.sh"
# source "$TYOS_DIR/tools/sh/util.sh"

# if [[ -z "$ESP32_INITIALIZED" ]]; then
log "initializing t3_esp32..."

# source "$TYOS_DIR/tools/sh/__init__.sh"
# source "$TYOS_DIR/tools/sh/util.sh"

export ESP32_DIR="$TYOS_DIR/src/ports/esp32"
export ESP32_SDK_DIR="$TYOS_DIR/src/ports/esp32/sdk"
export ESP32_SDK_TOOLS_DIR="$TYOS_DIR/src/ports/esp32/sdk_tools"
export ESP32_TOOLS_DIR="$TYOS_DIR/src/ports/esp32/tools"
export ESP32_SRC_DIR="$TYOS_DIR/src/ports/esp32/src"
export ESP32_BUILD_DIR="$TYOS_BUILD_DIR" #/t3_esp32


import_port_script setup_toolchain

# else
#     log "esp32 is already initialized"
# fi

ESP32_INITIALIZED=1
export ESP32_INITIALIZED

end_cmd

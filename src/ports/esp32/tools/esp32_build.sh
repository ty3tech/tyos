#!/bin/bash

begin_cmd
import_port_script init

tcd "$ESP32_SRC_DIR"
idf.py -B "$ESP32_BUILD_DIR" build


# "$IDF_PATH"/install.sh
# source "$IDF_PATH"/export.sh



# cmake --preset="$GTRPAL_PRESET" -G Ninja -B"$ESP32_BUILD_DIR" -S"$ESP32_DIR" -DPYTHON_DEPS_CHECKED=1 -DPYTHON=/home/tye/src/gtrpal/src/ports/esp32/sdk_tools/python_env/idf5.3_py3.12_env/bin/python -DESP_PLATFORM=1 -DCCACHE_ENABLE=0

# tcd "$ESP32_BUILD_DIR"
# ninja

end_cmd

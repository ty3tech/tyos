#!/bin/bash

begin_cmd

import_port_script init

tcd "$ESP32_SRC_DIR"
idf.py -B $ESP32_BUILD_DIR flash

# flash_esp32
# python src/ports/esp32/sdk_tools/python_env/bin/esptool.py --port /dev/ttyACM1

end_cmd
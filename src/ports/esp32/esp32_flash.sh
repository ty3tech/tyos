#!/usr/bin

cd "$GTRPAL_PATH"
source src/ports/esp32/setup_toolchain.sh
source src/ports/esp32/sdk_tools/python_env/bin/activate

python src/ports/esp32/sdk_tools/python_env/bin/esptool.py --port /dev/ttyACM1
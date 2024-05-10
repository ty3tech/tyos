#!/bin/bash

echo "PWD = $PWD"

source "$GTRPAL_DIR/tools/util.sh"

echo "PWD = $PWD"

tcd "$GTRPAL_DIR/build"

echo "PWD = $PWD"

# cmake -DPICO_BOARD=pico_w -DWIFI_SSID="whatamesh" -DWIFI_PASSWORD="gA2of96yQsgk" -CMAKE_BUILD_TYPE=Debug ..
echo "running cmake at $PWD/.."
cmake .. "--preset=$GTRPAL_PRESET"
tcd "$GTRPAL_PRESET/src/"
echo "running make at $PWD"
make
echo "flashing pico"
result=$(openocd -f interface/raspberrypi-swd.cfg -f target/rp2040.cfg -c "program gtrpal.elf verify reset exit")

if [[ $result -ne 0 ]]; then
    error "openocd failed with code $result"
else
    echo "run successful"
fi
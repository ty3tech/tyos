cd build/
# cmake -DPICO_BOARD=pico_w -DWIFI_SSID="whatamesh" -DWIFI_PASSWORD="gA2of96yQsgk" -CMAKE_BUILD_TYPE=Debug ..
cmake .. --preset=pico
cd pico/src/
make
openocd -f interface/raspberrypi-swd.cfg -f target/rp2040.cfg -c "program gtrpal.elf verify reset exit"

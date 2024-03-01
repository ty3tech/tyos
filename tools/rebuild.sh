cd ~/src/gtr_pal/
rm -rf build
mkdir build
cd build
# cmake -DPICO_BOARD=pico_w -DWIFI_SSID="whatamesh" -DWIFI_PASSWORD="gA2of96yQsgk" -CMAKE_BUILD_TYPE=Debug ..
cmake ..
cd ~/src/gtr_pal/build/src/
make
openocd -f interface/raspberrypi-swd.cfg -f target/rp2040.cfg -c "program gtr_pal.elf verify reset exit"

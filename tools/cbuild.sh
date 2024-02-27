cd ~/src/pico/pico-examples
rm -r ./build
mkdir build
cd build
cmake -DPICO_BOARD=pico_w -DWIFI_SSID="whatamesh" -DWIFI_PASSWORD="gA2of96yQsgk" -CMAKE_BUILD_TYPE=Debug ..

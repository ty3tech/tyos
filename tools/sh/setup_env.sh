#!/bin/bash

# install required packages for ARM development
sudo apt update && sudo apt install binutils-arm-none-eabi gcc-arm-none-eabi gdb-multiarch make cmake cmake-extras python3 python3-pip -y
# install required packages for openocd (pico build)
sudo apt install libtool libjim-dev pkgconf -y
# install required packages for RP2 builds
sudo apt install build-essential pkg-config libusb-1.0-0-dev libhidapi-dev cmake minicom -y


# read in bashrc and ensure these vars don't already exist
EXISTING=$(grep -n '### BEGIN T3 SECTION ###' ~/.bashrc)
if [ -n "$EXISTING" ]; then
    echo "Removing existing T3 section from ~/.bashrc::$EXISTING"
    sed -i '/### BEGIN T3 SECTION ###/,/### END T3 SECTION ###/d' ~/.bashrc
fi

HOSTNAME=$(hostname)

# add required env variables to bashrc 
echo 'Writing T3 section to ~/.bashrc'
echo '### BEGIN T3 SECTION ###' >> ~/.bashrc
echo '' >> ~/.bashrc
echo '# T3 and TYOS environment variables' >> ~/.bashrc
echo 'export T3_DIR="/home/tye/src/t3"' >> ~/.bashrc
echo 'export TYOS_DIR="$T3_DIR/tyos"' >> ~/.bashrc
echo 'export TYOS_PRESET="$HOSTNAME"' >> ~/.bashrc
echo 'export PICO_SDK_PATH="$TYOS_DIR/src/ports/rp2/sdk"' >> ~/.bashrc
echo '' >> ~/.bashrc
echo '# T3 and TYOS python and bash commands' >> ~/.bashrc
# echo 'export PATH="$TYOS_DIR/tools/sh:$PATH"' >> ~/.bashrc
echo 'export PATH="$TYOS_DIR/.venv/bin:$PATH"' >> ~/.bashrc
echo '### END T3 SECTION ###' >> ~/.bashrc
source ~/.bashrc
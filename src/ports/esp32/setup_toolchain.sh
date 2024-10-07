#!/usr/bin/bash


echo "Setting up ESP32 toolchain using IDF_PATH: $IDF_PATH..."

echo "calling install.sh..."
"$IDF_PATH/install.sh" all

# /usr/bin/python3 "$IDF_PATH"/tools/idf_tools.py export --prefer-system

echo "sourcing export.sh..."
# source "$IDF_PATH/export.sh"
source "$IDF_PATH/export.sh"

echo "Finished setting up ESP32 toolchain."

echo "PATH=$PATH"
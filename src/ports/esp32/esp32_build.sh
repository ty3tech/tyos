#!/bin/bash

source "$GTRPAL_DIR"/tools/__init__.sh

tcd ./src

"$IDF_PATH/install.sh"
source "$IDF_PATH"/export.sh

# cmake --preset=t3 .
cmake --preset=t3 -G Ninja -DPYTHON_DEPS_CHECKED=1 -DPYTHON=/home/tye/src/gtrpal/src/ports/esp32/sdk_tools/python_env/idf5.3_py3.12_env/bin/python -DESP_PLATFORM=1 -DCCACHE_ENABLE=0 /home/tye/src/gtrpal/src/ports/esp32/src

echo "GTRPAL_BUILD_DIR=$GTRPAL_BUILD_DIR"
tcd "$GTRPAL_BUILD_DIR"/gtrpal
make
tcd ..
ninja

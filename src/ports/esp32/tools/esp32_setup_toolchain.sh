#!/usr/bin/bash

begin_cmd

log "Setting up ESP32 toolchain using IDF_PATH: $IDF_PATH..."

# TODO: determine if these calls are necessary
# log "calling install.sh..."
# "$IDF_PATH/install.sh" all

# /usr/bin/python3 "$IDF_PATH"/tools/idf_tools.py export --prefer-system

log "sourcing export.sh..."
source "$IDF_PATH/export.sh"

log "Finished setting up ESP32 toolchain."

log "PATH=$PATH"

end_cmd
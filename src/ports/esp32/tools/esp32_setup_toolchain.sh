#!/usr/bin/bash

# source in case this is called standalone

begin_cmd

log "Setting up ESP32 toolchain using IDF_PATH: $IDF_PATH..."

SDK_VER=$(esp32_get_version)
log "ESP32 version: $SDK_VER"

PY_PATH=$ESP32_SDK_TOOLS_DIR/python_env
log "PY_PATH=$PY_PATH"

if [[ -d "$PY_PATH" ]]; then
    VERS=$(ls "$PY_PATH")

    mapfile -t VERS <<< "$VERS"
    
    for v in "${VERS[@]}"; do
        log "found Python env: $v"

        if [[ "$v" =~ ^idf$SDK_VER ]]; then
            log "python env exists for sdk version $SDK_VER"

            # TODO: this is the version of the python_env that should be set in the 
            # vscode esp-idf extension or debugging will not work
            
            PY_ENV_EXISTS=1
        fi
    done
fi

if [[ -z "$PY_ENV_EXISTS" ]]; then
    log "Python env does not exist for sdk version $SDK_VER"
    log "Creating python env for sdk version $SDK_VER..."
    # TODO: determine if these calls are necessary

    log "current py_venv=$VIRTUAL_ENV"
    log deactivating current python venv
    # PY_ENV_INSTALLED=1
    venv_deactivate
    
    log "calling install.sh..."
    "$IDF_PATH/install.sh" all
fi

# /usr/bin/python3 "$IDF_PATH"/tools/idf_tools.py export --prefer-system

log "sourcing export.sh..."
source "$IDF_PATH/export.sh"

log "Finished setting up ESP32 toolchain."

# if [[ -z "$PY_ENV_INSTALLED" ]]; then
#     log "deactivating esp32 python venv"
#     venv_deactivate
#     log re-activating python venv
#     venv_activate
# fi

end_cmd
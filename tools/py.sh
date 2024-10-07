#!/usr/bin/bash

# This script is used to run python scripts in the virtual environment
source "$GTRPAL_DIR/tools/util.sh"

# Check if the virtual environment is activated
if [ -z "$__ACTIVE_VIRTUAL_ENV" ]; then
    echo "activating the python virtual environment"
    echo "sourcing: $T3_PY_VENV_PATH/bin/activate"
    tcd "$T3_PY_VENV_PATH"/bin
    source ./activate
    __ACTIVE_VIRTUAL_ENV="$T3_PY_VENV_PATH"
    echo "python venv set to: $T3_PY_VENV_PATH"
    echo "PATH=$PATH"
    echo "VIRTUAL_ENV=$VIRTUAL_ENV"
fi

# Run the python script
echo "running python script $*"
"$T3_PY_VENV_PATH"/bin/python "$@"

__ACTIVE_VIRTUAL_ENV=

echo "python script finished"
#!/bin/bash

echo "BEGIN_RUNNING_GTRPAL"

source "$GTRPAL_DIR/tools/sh/__init__.sh"

"$GTRPAL_TOOLS_DIR"/sh/flash.sh
# "$GTRPAL_TOOLS_DIR"/sh/console.sh

echo "END_RUNNING_GTRPAL"

#!/bin/bash

echo "BEGIN_RUNNING_TYOS"

source "$TYOS_DIR/tools/sh/__init__.sh"

"$TYOS_TOOLS_DIR"/sh/flash.sh
# "$TYOS_TOOLS_DIR"/sh/console.sh

echo "END_RUNNING_TYOS"

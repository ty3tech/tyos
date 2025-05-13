#!/bin/bash
clear

echo "BEGIN_FLASHING_TYOS"
source "$TYOS_DIR/tools/sh/__init__.sh"

import_port_script flash

echo "END_FLASHING_TYOS"

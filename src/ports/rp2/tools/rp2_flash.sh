#!/usr/bin/bash

begin_cmd

import rp2_setup_toolchain.sh

openocd -f interface/cmsis-dap.cfg -c "transport select swd" -c "adapter speed 5000" -f target/$RP2_CHIPSET.cfg -c "program $GTRPAL_DIR/build/gtrpal/src/gtrpal.elf verify reset exit"

# info=$(picotool info)

# if [[ $info == "No accessible RP-series devices in BOOTSEL mode were found." ]]; then
#     error "RP2040 not detected"
#     exit 1
# fi

# picotool load "$GTRPAL_DIR/build/src/gtrpal.elf"

end_cmd
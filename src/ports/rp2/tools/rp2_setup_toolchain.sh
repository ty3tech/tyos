#!/usr/bin/bash

begin_cmd

if [[ -z "$RP2_CHIPSET" ]]; then
    if [[ "$HAL_BOARD" == "rp2pico2" ]]; then
        RP2_CHIPSET="rp2350"
    elif [[ "$HAL_BOARD" == "rp2pico" || "$HAL_BOARD" == "rp2picow" ]]; then
        RP2_CHIPSET="rp2040"
    else
        error "Unknown RP2 chipset"
        exit 1
    fi
fi

export RP2_CHIPSET
info "RP2 chipset is $RP2_CHIPSET"

end_cmd
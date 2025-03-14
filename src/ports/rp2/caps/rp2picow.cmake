
beginsection("RP2PICOW_CAPS")

include(${CMAKE_CURRENT_LIST_DIR}/rp2pico.cmake)

t3_add_board_specs(PICOW 1)

t3_add_available_hw_caps(
    HW_WIFI
    HW_BLE
)

t3_add_defs(IP_ADDR_T)

endsection()
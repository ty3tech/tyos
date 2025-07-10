beginsection("RP2PICO_CAPS")

include(${CMAKE_CURRENT_LIST_DIR}/rp2040.cmake)

t3_add_board_specs(PICO 1)

t3_add_board_specs(BOARD_STORAGE_DEVICE_COUNT 1)
t3_add_board_specs(BOARD_STORAGE_PARTITION_COUNT 1)
t3_add_board_specs(BOARD_FLASH_STORAGE_SIZE 2097152u) # pico/w have 2MB QSPI flash, however rp2040 supports up to 16MB

endsection()
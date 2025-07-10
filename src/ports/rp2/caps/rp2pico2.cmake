beginsection("RP2PICO2_CAPS")

include(${CMAKE_CURRENT_LIST_DIR}/rp2350.cmake)

t3_add_board_specs(PICO2 1)

t3_add_board_specs(BOARD_STORAGE_DEVICE_COUNT 1)
t3_add_board_specs(BOARD_STORAGE_PARTITION_COUNT 2)
t3_add_board_specs(BOARD_FLASH_STORAGE_SIZE 4194304u) # pico2 have 4MB QSPI flash, however rp2350 supports up to 16MB and 2 devices

endsection()
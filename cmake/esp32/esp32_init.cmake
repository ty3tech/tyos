if (NOT TARGET __t3_init_marker)
    add_library(__t3_init_marker INTERFACE)

    beginsection("ESP32_INIT")

    if (NOT DEFINED ESP32_SDK_PATH)
        var(ESP32_SDK_PATH ${T3_PORTS_PATH}/esp32/sdk)
    else()
        info("ESP32_SDK_PATH already set to ${ESP32_SDK_PATH}")
    endif()

    if (NOT DEFINED ESP32_BOARD)
        string(REPLACE "rp2" "" rp2_board "${HAL_BOARD}")
        var(PICO_BOARD "${rp2_board}")
    endif()
    
    endsection()
endif()

list(APPEND COMPONENTS
    hal
    newlib
    esptool_py
    esp_driver_gpio
    spi_flash
    esp_driver_gptimer
    t3_esp32
    main
)
list(REMOVE_DUPLICATES COMPONENTS)

list(APPEND T3_LINK_LIBS
    t3_common
    t3_hal
    t3_core
    t3_io
    t3_sys
)
list(REMOVE_DUPLICATES T3_LINK_LIBS)
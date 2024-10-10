
list(APPEND COMPONENTS
    newlib
    esptool_py
    esp_driver_gpio
    spi_flash
    esp_driver_gptimer
    t3_esp32
    main
)

list(APPEND T3_LINK_LIBS
    t3_common
    t3_hal
    t3_core
    t3_io
    t3_sys
)
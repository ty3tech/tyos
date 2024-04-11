t3_target_link_libraries(t3_sys
    t3_sys_modules
)

t3_configure_all()

t3_target_link_libraries(gtrpal
    t3_hal
    t3_core
    t3_io
    t3_audio
    t3_sys
    ${HAL_LIB_NAME}
)

t3_configure_target(gtrpal)

# set_target_properties(gtrpal PROPERTIES
#     SUFFIX .elf
#     LINK_DEPENDS "${STM_LINKER_FILE}"
# )
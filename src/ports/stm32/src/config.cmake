
add_library(t3_stm32
    __init__.c
    gpio.c
)

target_include_directories(t3_stm32 ${CMAKE_CURRENT_LIST_DIR}/inc)

t3_target_link_libraries(t3_stm32
    stm32_sdk
    t3_core
    t3_hal
)



function(get_target_sources out_var)
    list(APPEND tmp_var
        gpio.c
    )
    set(${out_var} ${tmp_var} PARENT_SCOPE)
endfunction()



macro(pre_configure_target target)
    # TODO: add any src/inc files here from the sdk based on configured modules/caps 
    # instead of alsways linking the entire sdk?
endmacro()



macro(post_configure_target target)
    log("INCLUDING STM32_SDK!")
    t3_target_link_libraries(${target}
        stm32_sdk
    )
endmacro()
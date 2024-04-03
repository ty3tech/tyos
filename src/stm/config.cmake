

macro(pre_configure_target target)
    # TODO: add any src/inc files here from the sdk based on configured modules/caps 
    # instead of alsways linking the entire sdk?
endmacro()



macro(post_configure_target target)
    target_link_libraries(t3_stm INTERFACE
        stm32_sdk
    )
endmacro()
if (NOT TARGET _t3_configure_marker)
    add_library(_t3_configure_marker INTERFACE)

    # set(T3_HAL_CAPS "")
    # set(T3_MODS "")
    # set(T3_HAL_CAPS_ENABLED "")
    # set(T3_MODS_ENABLED "")
    # set(T3_BOARD_SPECS "")

    define_property(GLOBAL PROPERTY T3_HAL_CAPS_ENABLED)
    define_property(GLOBAL PROPERTY T3_MODS_ENABLED)
    define_property(GLOBAL PROPERTY T3_BOARD_SPECS)
    define_property(GLOBAL PROPERTY T3_INCLUDE_PATHS)
    define_property(GLOBAL PROPERTY T3_COMP_DEFS)
    define_property(GLOBAL PROPERTY T3_LIBS)
    define_property(GLOBAL PROPERTY T3_PLUGINS)

    
    # set_property(GLOBAL PROPERTY T3_HAL_CAPS
    #     HAL_CAPS_TIME
    #     HAL_CAPS_DIVIDER
    #     HAL_CAPS_RAND
    #     HAL_CAPS_GPIO
    #     HAL_CAPS_IRQ
    #     HAL_CAPS_SPI
    #     HAL_CAPS_ADC
    #     HAL_CAPS_MATH
    #     HAL_CAPS_PIO
    #     HAL_CAPS_UART
    #     HAL_CAPS_I2C
    # )

    # set_property(GLOBAL PROPERTY T3_MODS
    #     #CORE
    #     T3_MOD_CORE_LOG
    #     T3_MOD_CORE_EVENTS
    #     T3_MOD_CORE_MATH
    #     T3_MOD_CORE_PLOT
    #     T3_MOD_CORE_RAND
    #     T3_MOD_CORE_TIME
    #     #IO
    #     T3_MOD_IO_SPI
    #     T3_MOD_IO_CONTROLS
    #     T3_MOD_IO_LCD
    #     T3_MOD_IO_MCP3200
    #     T3_MOD_IO_PEAK_DETECT
    #     T3_MOD_IO_PWM
    #     T3_MOD_IO_SN74595
    #     #AUDIO
    #     T3_MOD_AUDIO_EFFECTS
    #     T3_MOD_AUDIO_FREQ_MON
    #     T3_MOD_AUDIO_MUSIC
    #     T3_MOD_AUDIO_PLAYBACK
    #     T3_MOD_AUDIO_SN74689
    #     T3_MOD_AUDIO_SONG
    #     T3_MOD_AUDIO_SOUND
    #     T3_MOD_AUDIO_SPECTRUM
    # )


    macro(print_configs name)
        header("${name}")
        foreach(config ${${name}})
            log("    ${config}")
        endforeach(config)
        header()
    endmacro()


    function(t3_configure_all)
        beginsection("CONFIGURE_TARGETS")

        get_property(board_specs GLOBAL PROPERTY T3_BOARD_SPECS)
        get_property(mods_list GLOBAL PROPERTY T3_MODS_ENABLED)
        get_property(caps_list GLOBAL PROPERTY T3_HAL_CAPS_ENABLED)
        get_property(inc_paths GLOBAL PROPERTY T3_INCLUDE_PATHS)
        get_property(comp_defs GLOBAL PROPERTY T3_COMP_DEFS)
        get_property(libs GLOBAL PROPERTY T3_LIBS)
        print_configs(libs)
        print_configs(board_specs)
        print_configs(mods_list)
        print_configs(caps_list)
        print_configs(inc_paths)
        print_configs(comp_defs)

        foreach (lib ${libs})
            t3_configure_target(${lib})
        endforeach()

        endsection()
    endfunction()

    function(t3_configure_target target)
        log("configuring target: ${target}")

        get_property(all_mods GLOBAL PROPERTY T3_MODS)
        get_property(all_hal_caps GLOBAL PROPERTY T3_HAL_CAPS)
        get_property(board_specs GLOBAL PROPERTY T3_BOARD_SPECS)
        get_property(mods_list GLOBAL PROPERTY T3_MODS_ENABLED)
        get_property(caps_list GLOBAL PROPERTY T3_HAL_CAPS_ENABLED)
        get_property(inc_paths GLOBAL PROPERTY T3_INCLUDE_PATHS)
        get_property(comp_defs GLOBAL PROPERTY T3_COMP_DEFS)
        get_property(plugins GLOBAL PROPERTY T3_PLUGINS)

        if (${target} STREQUAL ${CMAKE_PROJECT_NAME})
            log("configuring exe")
            set(is_exe 1)
        else()
            set(is_exe 0)
        endif()
        
        foreach(comp_def ${comp_defs})
            log("    adding COMP_DEF: ${comp_def}")
            target_compile_definitions(${target} INTERFACE ${comp_def})            
        endforeach(comp_def ${comp_defs})

        foreach(inc_path ${inc_paths})
            # if (${is_exe} GREATER 0)
            #     log("EXE including dirs: ${inc_path}")
            # else()
            log("    adding INC_PATH: ${inc_path}")
            # endif()
            target_include_directories(${target} INTERFACE ${inc_path})
        endforeach()
        
        foreach(SPEC ${board_specs})
            log("    adding BOARD_SPEC: ${SPEC}")
            target_compile_definitions(${target} INTERFACE ${SPEC})
        endforeach()

        foreach(MOD ${all_mods})
            list(FIND mods_list ${MOD} INDEX)
            
            if(${INDEX} GREATER -1)
                log("    adding T3_MOD: ${MOD}")
                # add_compile_definitions(${MOD}=1)
                target_compile_definitions(${target} INTERFACE ${MOD})
            else()
                # log("    disabling module: ${MOD}")
                # target_compile_definitions(${target} PUBLIC ${MOD}=0)
            endif()
        endforeach()

        foreach(CAP ${all_hal_caps})
            list(FIND caps_list ${CAP} INDEX)
            if(${INDEX} GREATER -1)
                log("   adding HAL_CAP: ${CAP}")
                target_compile_definitions(${target} INTERFACE ${CAP})
            else()
                # log("   disabling hal_cap: ${CAP}")
                # target_compile_definitions(${target} ${CAP}=0)
            endif()
        endforeach()

        if (plugins)
            log("enabling plugins: ${plugins}")

            string(APPEND init_func
            "plugins_${plugin}_init();"
            )
            target_compile_definitions(${target} INTERFACE "PLUGINS_ENABLED=\"t3/plugins/${plugins}/module.h\"")

            if (${is_exe})
                foreach(plugin ${plugins})
                    t3_target_link_libraries(${target} PRIVATE plugin_${plugin})
                endforeach()
            endif()
        else()
            log("no plugins enabled: ${plugins}")
        endif()
        
    endfunction(t3_configure_target)
 endif()
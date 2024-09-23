if (NOT TARGET _t3_configure_marker)
    add_library(_t3_configure_marker INTERFACE)


    # available capabilities are defined in src/os/caps.cmake

    define_property(GLOBAL PROPERTY HAL_CAPS_ENABLED)
    define_property(GLOBAL PROPERTY OS_CAPS_ENABLED)
    define_property(GLOBAL PROPERTY T3_BOARD_SPECS)
    define_property(GLOBAL PROPERTY T3_INCLUDE_PATHS)
    define_property(GLOBAL PROPERTY T3_COMP_DEFS)
    define_property(GLOBAL PROPERTY T3_LIBS)
    define_property(GLOBAL PROPERTY T3_MODULES)


    macro(print_configs name)
        header("${name}")
        foreach(config ${${name}})
            log("    ${config}")
        endforeach(config)
        header()
    endmacro()


    macro (has_caps caps_name out_enabled)
        string(CONCAT hal_caps_name "HAL_CAPS_" ${caps_name})
        string(CONCAT os_caps_name "OS_CAPS_" ${caps_name})

        propg(HAL_CAPS_ENABLED hal_caps)
        propg(OS_CAPS_ENABLED os_caps)

        list(FIND hal_caps ${hal_caps_name} hal_enabled)
        list(FIND os_caps ${os_caps_name} os_enabled)

        set(out_enabled (${hal_enabled} AND ${os_enabled}))
    endmacro()


    function(t3_configure_all)
        beginsection("CONFIGURE_TARGETS")

        get_property(board_specs GLOBAL PROPERTY T3_BOARD_SPECS)
        get_property(mods_list GLOBAL PROPERTY OS_CAPS_ENABLED)
        get_property(caps_list GLOBAL PROPERTY HAL_CAPS_ENABLED)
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

        get_property(all_mods GLOBAL PROPERTY OS_CAPS)
        get_property(all_hal_caps GLOBAL PROPERTY HAL_CAPS)
        get_property(board_specs GLOBAL PROPERTY T3_BOARD_SPECS)
        get_property(mods_list GLOBAL PROPERTY OS_CAPS_ENABLED)
        get_property(caps_list GLOBAL PROPERTY HAL_CAPS_ENABLED)
        get_property(inc_paths GLOBAL PROPERTY T3_INCLUDE_PATHS)
        get_property(comp_defs GLOBAL PROPERTY T3_COMP_DEFS)
        get_property(modules GLOBAL PROPERTY T3_MODULES)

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
                log("    adding OS_CAPS: ${MOD}")
                # add_compile_definitions(${MOD}=1)
                target_compile_definitions(${target} INTERFACE ${MOD}=1)
            else()
                # log("    disabling module: ${MOD}")
                # target_compile_definitions(${target} PUBLIC ${MOD}=0)
            endif()
        endforeach()

        foreach(CAP ${all_hal_caps})
            list(FIND caps_list ${CAP} INDEX)
            if(${INDEX} GREATER -1)
                log("   adding HAL_CAP: ${CAP}")
                target_compile_definitions(${target} INTERFACE ${CAP}=1)
            else()
                # log("   disabling hal_cap: ${CAP}")
                # target_compile_definitions(${target} ${CAP}=0)
            endif()
        endforeach()

        if (modules)
            log("enabling modules: ${modules}")

            # string(APPEND init_func
            #     "modules_${modules}_init();"
            # )
            # target_compile_definitions(${target} INTERFACE "MODULES_ENABLED=\"t3/modules/${modules}/module.h\"")
            
            
            if (${is_exe})
                foreach(plugin ${modules})
                    log("linking module ${modules} to exe")
                    t3_target_link_libraries(${target} PRIVATE module_${plugin})
                endforeach()
            endif()
        else()
            log("no modules enabled: ${modules}")
        endif()
        
    endfunction(t3_configure_target)
endif()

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

    get_property(hw_caps_list GLOBAL PROPERTY HW_CAPS_ENABLED)
    get_property(hal_caps_list GLOBAL PROPERTY HAL_CAPS_ENABLED)
    get_property(os_caps_list GLOBAL PROPERTY OS_CAPS_ENABLED)
    get_property(board_specs GLOBAL PROPERTY T3_BOARD_SPECS)
    get_property(inc_paths GLOBAL PROPERTY T3_INCLUDE_PATHS)
    get_property(comp_defs GLOBAL PROPERTY T3_COMP_DEFS)
    get_property(libs GLOBAL PROPERTY T3_LIBS)
    print_configs(libs)
    print_configs(board_specs)
    print_configs(hw_caps_list)
    print_configs(hal_caps_list)
    print_configs(os_caps_list)
    print_configs(inc_paths)
    print_configs(comp_defs)

    foreach (lib ${libs})
        t3_configure_target(${lib})
    endforeach()

    endsection()
endfunction()

function(t3_configure_target target)
    if (NOT TARGET ${target})
        warn("t3_configure_target: TARGET '${target}' not found")
        return()
    endif()

    beginsection("configuring target: ${target}")

    get_property(all_os_caps GLOBAL PROPERTY OS_CAPS)
    get_property(all_hal_caps GLOBAL PROPERTY HAL_CAPS)
    get_property(board_specs GLOBAL PROPERTY T3_BOARD_SPECS)
    get_property(os_caps_list GLOBAL PROPERTY OS_CAPS_ENABLED)
    get_property(hal_caps_list GLOBAL PROPERTY HAL_CAPS_ENABLED)
    get_property(inc_paths GLOBAL PROPERTY T3_INCLUDE_PATHS)
    get_property(comp_defs GLOBAL PROPERTY T3_COMP_DEFS)
    get_property(modules GLOBAL PROPERTY T3_MODULES)

    is_target_exe(${target})
    
    foreach(comp_def ${comp_defs})
        log("    adding COMP_DEF: ${comp_def}")
        t3_target_compile_definitions(${target} FORCE DEFS ${comp_def})            
    endforeach(comp_def ${comp_defs})

    t3_target_include_directories(${target} FORCE INC_DIRS ${inc_paths})

    # foreach(inc_path ${inc_paths})
    #     # if (${is_exe} GREATER 0)
    #     #     log("EXE including dirs: ${inc_path}")
    #     # else()
    #     log("    adding INC_PATH: ${inc_path}")
    #     # endif()
    # endforeach()
    
    foreach(SPEC ${board_specs})
        log("    adding BOARD_SPEC: ${SPEC}")
        t3_target_compile_definitions(${target} FORCE DEFS ${SPEC})
    endforeach()

    foreach(CAP ${all_os_caps})
        list(FIND os_caps_list ${CAP} INDEX)
        
        if(${INDEX} GREATER -1)
            log("    adding OS_CAPS: ${CAP}")
            # add_compile_definitions(${MOD}=1)
            t3_target_compile_definitions(${target} FORCE DEFS ${CAP}=1)
            global_add(CAPS ${CAP})
        else()
            # log("    disabling module: ${MOD}")
            # target_compile_definitions(${target} PUBLIC ${MOD}=0)
        endif()
    endforeach()

    foreach(CAP ${all_hal_caps})
        list(FIND hal_caps_list ${CAP} INDEX)
        if(${INDEX} GREATER -1)
            log("   adding HAL_CAP: ${CAP}")
            t3_target_compile_definitions(${target} FORCE DEFS ${CAP}=1)
            global_add(CAPS ${CAP})
        else()
            # log("   disabling hal_cap: ${CAP}")
            # target_compile_definitions(${target} ${CAP}=0)
        endif()
    endforeach()

    if (${is_exe})
        if (${T3_SEPARATE_LIBS})
            if (modules)
                log("enabling modules: ${modules}")
                foreach(module ${modules})
                    log("linking module ${module} to exe target ${target}")
                    t3_target_link_libraries(${target} FORCE SCOPE PRIVATE LIBS ${module})
                endforeach()
            else()
                log("no modules enabled: ${modules}")
            endif()
        else()
            # build combined output lib/exe
            # beginsection("GTRPAL_COMBINED_LIB")
            # global_read(sources T3_COMBINED_SOURCES)
            # global_read(inc_dirs T3_INCLUDE_PATHS)

            # if (${CREATE_HEADERS_LIB})

            #     t3_target_sources(${target} FORCE SCOPE ${HEADERS_TARGET_SCOPE} SOURCES ${sources})
            #     t3_target_include_directories(${target}_headers FORCE INC_SCOPE ${HEADERS_INC_SCOPE} INC_DIRS ${inc_dirs})
            #     t3_target_compile_definitions(${target} FORCE DEF_SCOPE ${HEADERS_DEF_SCOPE} DEFS ${comp_defs})
            # endif()

            # log("creating combined lib with sources: \n${sources}\nand include dirs: \n${inc_dirs}")
            # t3_target_sources(${target} FORCE SCOPE PRIVATE SOURCES ${sources})
            # t3_target_include_directories(${target} FORCE INC_SCOPE PUBLIC INC_DIRS ${inc_dirs})
            # endsection()
        endif()
    endif()

    clear_temps()
    endsection()    
endfunction(t3_configure_target)
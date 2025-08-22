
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
        info("    ${config}")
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

    global_read(caps HW_CAPS HAL_CAPS OS_CAPS)
    global_read(reqs HAL_REQS OS_REQS)

    get_property(board_specs GLOBAL PROPERTY T3_BOARD_SPECS)
    get_property(inc_paths GLOBAL PROPERTY T3_INCLUDE_PATHS)
    get_property(comp_defs GLOBAL PROPERTY T3_COMP_DEFS)
    get_property(modules GLOBAL PROPERTY T3_MODULES)

    is_target_exe(${target})
    
    foreach(comp_def ${comp_defs})
        info("    adding COMP_DEF: ${comp_def}")
        t3_target_compile_definitions(${target} FORCE DEFS ${comp_def})            
    endforeach(comp_def ${comp_defs})

    t3_target_include_directories(${target} FORCE INC_DIRS ${inc_paths})

    foreach(SPEC ${board_specs})
        info("    adding BOARD_SPEC: ${SPEC}")
        t3_target_compile_definitions(${target} FORCE DEFS ${SPEC})
    endforeach()

    # gather all required and dependent capabilities
    foreach(req IN LISTS reqs)
        t3_verify_cap_reqs(CAPS ${caps} REQ ${req})
    endforeach()

    foreach(req IN LISTS OUT_SUBREQS)
        info("    adding CAPS definition to target: CAPS_${req}")
        t3_target_compile_definitions(${target} FORCE DEFS CAPS_${req}=1)
        global_add(CAPS ${req})
    endforeach()

    if ("${target}" STREQUAL "t3_common")
        global_read(hal_common HAL_COMMON_LIBS)

        if ("${hal_common}" STREQUAL "")
            info("HAL_COMMON_LIBS not set")
        else()
            info("adding HAL_COMMON_LIBS to t3_common: ${hal_common}")
            t3_mirrored_link_libraries(${target} FORCE SCOPE PUBLIC LIBS ${hal_common})
        endif()
    endif()

    if (${is_exe})
        info("configuring exe: ${target}")

        if (${T3_SEPARATE_LIBS})
            if (modules)
                info("enabling modules: ${modules}")
                foreach(module ${modules})
                    info("linking module ${module} to exe target ${target}")
                    t3_target_link_libraries(${target} FORCE LINK_SCOPE PRIVATE LIBS ${module})
                endforeach()
            else()
                info("no modules enabled: ${modules}")
            endif()
        else()
            global_read(link_libs T3_LINK_LIBS)
            if (link_libs)
                info("linking libs: ${link_libs}")
                # TODO: this throws a bunch of warnings about not finding the libs
                # because T3_SEPARATE_LIBS is FALSE but the libs are still being added
                # to T3_LINK_LIBS. with T3_SEPARATE_LIBS off, T3_LINK_LIBS should only
                # contain external dependencies, not internal ones (i.e. sdk libs, etc.)
                foreach(lib ${link_libs})
                    if (TARGET ${lib})
                        info("linking lib ${lib} to exe target ${target}")
                        t3_target_link_libraries(${target} FORCE LIBS ${lib})
                    else()
                        warn("exe link_lib ${lib} not found")
                    endif()
                endforeach()
            else()
                info("no libs enabled: ${link_libs}")
            endif()
        endif()
    endif()

    clear_temps()
    endsection()    
endfunction(t3_configure_target)
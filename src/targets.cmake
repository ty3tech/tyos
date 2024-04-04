
if (NOT TARGET _t3_targets_marker)
    add_library(_t3_targets_marker INTERFACE)

    function(t3_add_defs)
        get_property(comp_defs GLOBAL PROPERTY T3_COMP_DEFS)
        list(APPEND comp_defs ${ARGN})
        set_property(GLOBAL PROPERTY T3_COMP_DEFS ${comp_defs})
    endfunction()

    function(t3_add_mods)
        if(NOT ARGN)
            message(FATAL_ERROR "No modules provided.")
        endif()

        get_property(mods_list GLOBAL PROPERTY T3_MODS_ENABLED)

        # log("adding t3_mods: ${ARGN}")
        # if(NOT mods_list)
        #     message(FATAL_ERROR "no mods list!")
        # endif()
        list(APPEND mods_list ${ARGN})
        set_property(GLOBAL PROPERTY T3_MODS_ENABLED ${mods_list})
        # log("T3_MODS_ENABLED set to ${mods_list}")
    endfunction(t3_add_mods)

    function(t3_add_hal_caps)
        if(NOT ARGN)
            message(FATAL_ERROR "No hal_caps provided.")
        endif()

        get_property(caps_list GLOBAL PROPERTY T3_HAL_CAPS_ENABLED)

        # log("adding hal_caps: ${ARGN}")
        # if(NOT caps_list)
        #     message(FATAL_ERROR "no hal_caps list!")
        # endif()
        list(APPEND caps_list ${ARGN})
        set_property(GLOBAL PROPERTY T3_HAL_CAPS_ENABLED ${caps_list})
        # log("T3_HAL_CAPS_ENABLED set to ${caps_list}")
    endfunction(t3_add_hal_caps)
    
    function(t3_add_board_specs name)
        # if (NOT name OR NOT value)
        #     message(FATAL_ERROR "No board specs provided.")
        # endif()

        get_property(specs GLOBAL PROPERTY T3_BOARD_SPECS)

        # log("adding board specs: ${name}=${value}")
        if(${ARGN})
            log("added board_spec: ${name}=${ARGN}")
            list(APPEND specs "${name}=${ARGN}")
        else()
            list(APPEND specs "${name}")
        endif()

        set_property(GLOBAL PROPERTY T3_BOARD_SPECS ${specs})
    endfunction(t3_add_board_specs)


    function(t3_gather_includes src_root)
        log("GATHERING INCLUDE DIRS")
        file(GLOB lib_dirs ${src_root}/*/include)
        set_property(GLOBAL PROPERTY T3_INCLUDE_PATHS ${lib_dirs})
        foreach(lib_dir ${lib_dirs})
            log("found lib dir: ${lib_dir}")
            # file(GLOB lib_dirs ${src_root}/*)
        endforeach()
    endfunction()

    function(t3_include_hal_caps)
        log("t3_add_hal_caps: ${ARGN}")
        foreach (caps_file ${ARGN})
            if (EXISTS ${caps_file})
                log("including caps file: ${caps_file}")
                include(${caps_file})
            else()
                warn("no caps file found: ${caps_file}")
            endif()
        endforeach()
    endfunction()


    function(t3_add_include_paths)
        get_property(inc_paths GLOBAL PROPERTY T3_INCLUDE_PATHS)
        foreach (inc_path ${ARGN})
            log("adding global INCLUDE: ${inc_path}")
            list(APPEND inc_paths ${inc_path})
        endforeach()
        set_property(GLOBAL PROPERTY T3_INCLUDE_PATHS ${inc_paths})
    endfunction()
    

    function(t3_create_libraries src_root lib_name)
        header("CREATING LIB: t3_${lib_name}")
        set(lib_src_path ${src_root}/${lib_name})

        if (EXISTS ${lib_src_path}/config.cmake)
            log("pre-configuring t3_${lib_name}")
            include(${lib_src_path}/config.cmake)
        endif()

        if (COMMAND pre_configure_target)
            pre_configure_target(t3_${lib_name})
        endif()

        t3_add_library(t3_${lib_name})

        if (EXISTS ${lib_src_path}/__init__.c)
            t3_target_sources(t3_${lib_name} PUBLIC ${lib_src_path}/__init__.c)
        endif()
        
        # scan for modules
        if (COMMAND get_target_sources)
            get_target_sources(files)
            log("got custom sources for lib: ${lib_name}")
            log("${files}")
        else()    
            file(GLOB files ${lib_src_path}/*.c)
        endif()
        
        # log("searching for mods in: ${lib_src_path}/*.c")
        foreach(mod ${files})
            string(REPLACE "${lib_src_path}/" "" mod ${mod})
            string(REPLACE ".c" "" mod ${mod})
            if (mod STREQUAL "__init__")
                continue()
            else()
                if (COMMAND pre_configure_target)
                    pre_configure_target(t3_${lib_name}_${mod})
                endif()

                # log("creating lib: t3_${lib_name}_${mod}")
                # t3_target_sources(t3_${lib_name} PUBLIC ${mod}.c)
                t3_add_library(t3_${lib_name}_${mod})
                log("adding include path: ${lib_src_path}/include}")
                target_include_directories(t3_${lib_name}_${mod} PUBLIC ${lib_src_path}/include)
                if (EXISTS ${lib_src_path}/__init__.c)
                    t3_target_sources(t3_${lib_name}_${mod} PUBLIC ${lib_src_path}/__init__.c)
                endif()
                t3_target_sources(t3_${lib_name}_${mod} PUBLIC ${lib_src_path}/${mod}.c)
                target_link_libraries(t3_${lib_name} PUBLIC t3_${lib_name}_${mod})

                t3_configure_target(t3_${lib_name}_${mod})

                if (COMMAND post_configure_target)
                    post_configure_target(t3_${lib_name}_${mod})
                endif()
            endif()
        endforeach()

        if (EXISTS ${lib_src_path}/deps.cmake)
            log("configuring ${lib_name} dependencies")
            include(${src_root}/${lib_name}/deps.cmake)
        endif()
        
        t3_configure_target(t3_${lib_name})

        if (COMMAND post_configure_target)
            post_configure_target(t3_${lib_name})
        endif()
    endfunction()

    function(t3_target_sources target scope)
        log("    targeting src: ${target} ${scope} (${ARGN})")
        target_sources(${target} ${scope} ${ARGN})
    endfunction()

endif()
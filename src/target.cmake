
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
        foreach (def ${ARGN})
            set(${def} 1)
            log("#define ${def}")
        endforeach ()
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
        log("appending HAL_CAPS: ${ARGN}")
        list(APPEND caps_list ${ARGN})
        set_property(GLOBAL PROPERTY T3_HAL_CAPS_ENABLED ${caps_list})
        foreach (cap ${ARGN})
            set(${cap} 1)
            log("#define ${cap}")
        endforeach ()
        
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



    macro(t3_include_hal_caps)
        log("t3_add_hal_caps: ${ARGN}")
        foreach (caps_file ${ARGN})
            if (EXISTS ${caps_file})
                log("including caps file: ${caps_file}")
                include(${caps_file})
            else()
                warn("no caps file found: ${caps_file}")
            endif()
        endforeach()
    endmacro()


    
    function(t3_gather_includes src_root)
        # log("gathering include dirs from root: ${src_root}")
        
        file(GLOB_RECURSE lib_dirs LIST_DIRECTORIES TRUE ${src_root}/*)
        # t3_add_include_paths(${lib_dirs})
        # set_property(GLOBAL PROPERTY T3_INCLUDE_PATHS ${lib_dirs})
        foreach(lib_dir ${lib_dirs})
            if (IS_DIRECTORY ${lib_dir})
                get_filename_component(dir_name ${lib_dir} NAME)
                if (${dir_name} STREQUAL "inc")
                    # log("found inc dir: ${lib_dir}")
                    list(APPEND includes ${lib_dir})
                else()
                    t3_gather_includes(${lib_dir})
                endif()
            endif()
            # t3_gather_includes(${lib_dir})
        endforeach()

        if (DEFINED includes)
            t3_add_include_paths(${includes})
        endif()
    endfunction()


    function(t3_add_include_paths)
        get_property(inc_paths GLOBAL PROPERTY T3_INCLUDE_PATHS)
        foreach (inc_path ${ARGN})
            # log("adding global INCLUDE: ${inc_path}")
            if (${inc_path} IN_LIST inc_paths)
                # log("ignoring duplicate inc path: ${inc_path}")
            else()
                # log("appending include path: ${inc_path}")
                list(APPEND inc_paths ${inc_path})
            endif()
        endforeach()
        set_property(GLOBAL PROPERTY T3_INCLUDE_PATHS ${inc_paths})
    endfunction()
    

    macro(t3_add_library lib_name)
        log("creating LIB: ${lib_name} [STATIC]")
        add_library(${lib_name} STATIC ${ARGN})
        t3_add_target(${lib_name})
    endmacro()

    macro(t3_add_executable target_name)
        t3_add_target(${target_name})
        error("t3_add_executable should be implemented by the port platform!")
    endmacro()

    macro(t3_add_target target_name)
        log("adding TARGET ${target_name} to T3_LIBS")
        list(APPEND T3_LIBS ${target_name})
        t3_promote_common_scope_vars()
    endmacro()


    macro(t3_target_link_libraries target_name)
        log("LINKING TARGET: ${target_name} [PUBLIC]")
        set(ELF_NAME ${target_name}.elf)
        if (TARGET ${ELF_NAME})
            foreach(lib ${ARGN})
                target_link_libraries(
                    ${ELF_NAME}
                    PUBLIC
                    ${lib})
            endforeach(lib ${ARGN})
        elseif (TARGET ${target_name})
            foreach(lib ${ARGN})
                log("    linking: ${target_name}->${lib}")
                target_link_libraries(
                    ${target_name}
                    PUBLIC
                    ${lib})
            endforeach(lib ${ARGN})
        else()
            warn("unable to find link target: ${target_name}")
        endif()
    endmacro()
    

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
            file(GLOB files ${lib_src_path}/**/*.c)
        endif()
        
        # log("searching for mod_files in: ${lib_src_path}/*.c")
        foreach(mod_path ${files})
            get_filename_component(mod_file ${mod_path} NAME)
            
            string(REPLACE "${lib_src_path}/" "" mod_name ${mod_path})
            string(REPLACE "${mod_name}/" "" mod_file ${mod_file})
            string(REPLACE "/${mod_file}" "" mod_name ${mod_name})
            string(REPLACE "/${mod_file}" "" mod_dir ${mod_path})

            log("mod_name: ${mod_name}")
            log("mod_file: ${mod_file}")

            if (mod_file STREQUAL "__init__")
                continue()
            else()
                if (COMMAND pre_configure_target)
                    pre_configure_target(t3_${mod_name})
                endif()

                # log("creating lib: t3_${lib_name}_${mod_file}")
                # t3_target_sources(t3_${lib_name} PUBLIC ${mod_file}.c)
                t3_add_library(t3_${mod_name})
                log("adding include path: ${lib_src_path}/inc}")
                target_include_directories(t3_${mod_name} PUBLIC ${mod_dir}/inc)
                if (EXISTS ${mod_dir}/__init__.c)
                    t3_target_sources(t3_${mod_name} PUBLIC ${mod_dir}/__init__.c)
                endif()
                t3_target_sources(t3_${mod_name} PUBLIC ${mod_dir}/${mod_file})
                target_link_libraries(t3_${lib_name} PUBLIC t3_${mod_name})

                # t3_configure_target(t3_${mod_name})

                if (COMMAND post_configure_target)
                    post_configure_target(t3_${mod_name})
                endif()
            endif()
        endforeach()

        if (EXISTS ${lib_src_path}/deps.cmake)
            log("configuring ${lib_name} dependencies")
            include(${src_root}/${lib_name}/deps.cmake)
        else()
            warn("no deps.cmake file exists for lib: ${lib_name}")
        endif()
        
        # t3_configure_target(t3_${lib_name})

        if (COMMAND post_configure_target)
            post_configure_target(t3_${lib_name})
        endif()

        t3_promote_common_scope_vars()
    endfunction()


    function(t3_target_sources target scope)
        log("    targeting src: ${target} ${scope} (${ARGN})")
        target_sources(${target} ${scope} ${ARGN})
    endfunction()

    
    
    function(t3_is_defined def out_var)
        get_property(hal_caps GLOBAL PROPERTY T3_HAL_CAPS_ENABLED)

        foreach (hal_cap ${hal_caps})
            if ("${def}" STREQUAL "${hal_cap}")
                log("is_defined: ${def}")
                set(${out_var} 1 PARENT_SCOPE)
                return()
            endif()
        endforeach ()
        
        get_property(comp_defs GLOBAL PROPERTY T3_COMP_DEFS)

        foreach (comp_def ${comp_defs})
            if ("${def}" STREQUAL "${comp_def}")
                log("is_defined: ${def}")
                set(${out_var} 1 PARENT_SCOPE)
                return()
            endif()
        endforeach ()

        log("${def} is not defined")
        set(${out_var} 0 PARENT_SCOPE)
    endfunction()


    macro(t3_target_conditional_source target scope def)
        t3_is_defined(${def} is_def)
        if (${is_def} EQUAL 1)
            log("targetting CONDITIONAL SOURCE: ${ARGN}")
            t3_target_sources(${target} ${scope} ${ARGN})
        else()
            log("skipping CONDITIONAL SOURCE: ${ARGN}")
        endif()
    endmacro()
    
endif()
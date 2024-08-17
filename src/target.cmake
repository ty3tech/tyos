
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

        get_property(mods_list GLOBAL PROPERTY OS_CAPS_ENABLED)

        # log("adding t3_mods: ${ARGN}")
        # if(NOT mods_list)
        #     message(FATAL_ERROR "no mods list!")
        # endif()
        list(APPEND mods_list ${ARGN})
        set_property(GLOBAL PROPERTY OS_CAPS_ENABLED ${mods_list})
        foreach (def ${ARGN})
            set(${def} 1)
            log("#define ${def}")
        endforeach ()
        # log("OS_CAPS_ENABLED set to ${mods_list}")
    endfunction(t3_add_mods)


    function(t3_add_hal_caps)
        if(NOT ARGN)
            message(FATAL_ERROR "No hal_caps provided.")
        endif()

        get_property(caps_list GLOBAL PROPERTY HAL_CAPS_ENABLED)

        # log("adding hal_caps: ${ARGN}")
        # if(NOT caps_list)
        #     message(FATAL_ERROR "no hal_caps list!")
        # endif()
        log("appending HAL_CAPS: ${ARGN}")
        list(APPEND caps_list ${ARGN})
        set_property(GLOBAL PROPERTY HAL_CAPS_ENABLED ${caps_list})
        foreach (cap ${ARGN})
            set(${cap} 1)
            log("#define ${cap}")
        endforeach ()
        
        # log("HAL_CAPS_ENABLED set to ${caps_list}")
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
    

    macro(t3_add_library lib_name scope)
        log("creating LIB: ${lib_name} [${scope}]")
        if (${ARGN})
            add_library(${lib_name} ${scope} ${ARGN})
        else()
            add_library(${lib_name} ${scope})
        endif()
        t3_add_target(${lib_name})
    endmacro()

    macro(t3_add_executable exe_name)
        log("creating EXE: ${exe_name}")
        add_executable(${exe_name} ${ARGN})
        set(T3_EXE_NAME ${exe_name})
        t3_add_target(${exe_name})
    endmacro()

    macro(t3_add_target target_name)
        log("adding TARGET ${target_name} to T3_LIBS")
        get_property(libs GLOBAL PROPERTY T3_LIBS)
        list(APPEND libs ${target_name})
        set_property(GLOBAL PROPERTY T3_LIBS ${libs})
    endmacro()


    macro(t3_target_link_libraries target scope)
        if (${ARGC} LESS 3)
            error("expected a target, scope and at least one dependency")
        endif()

        log("linking target ${target} to: [${scope}] ${ARGN}")
        target_link_libraries(${target} ${scope} ${ARGN})
    
        # set(ELF_NAME ${target_name}.elf)
        # if (TARGET ${ELF_NAME})
        #     log("LINKING EXE TARGET: ${target_name} [PRIVATE]")
        #     foreach(lib ${ARGN})
        #         target_sources(${target_name} PRIVATE $<TARGET_OBJECTS:${lib}>)
        #         # target_link_libraries(
        #         #     ${ELF_NAME}
        #         #     PUBLIC
        #         #     $<TARGET_OBJECTS:${lib}>)
        #     endforeach(lib ${ARGN})
        # elseif (TARGET ${target_name})
        #     log("LINKING TARGET: ${target_name} [INTERFACE]")
        #     foreach(lib ${ARGN})
        #         log("    linking: ${target_name}->${lib}")
        #         target_sources(${target_name} PRIVATE $<TARGET_OBJECTS:${lib}>)
        #         target_link_libraries(
        #             ${target_name}
        #             PUBLIC
        #             $<TARGET_OBJECTS:${lib}>)
        #     endforeach(lib ${ARGN})
        # else()
        #     warn("unable to find link target: ${target_name}")
        # endif()
    endmacro()
    

    macro(t3_create_headers_lib lib_name)
        set(headers_lib ${lib_name}_headers)
        log("creating headers lib: ${headers_lib}")
        t3_add_library(${headers_lib} INTERFACE)
        t3_target_include_directories(${headers_lib} INTERFACE ${ARGN})
    endmacro()


    function(t3_create_impl_lib lib_name)
        log("creating impl lib: ${lib_name}")
        t3_add_library(${lib_name} INTERFACE)

        if (${ARGC} GREATER 1)
            t3_target_sources(${lib_name} INTERFACE ${ARGN})
        endif()

        string(TOUPPER ${lib_name} target_upper)
        target_compile_definitions(${lib_name} INTERFACE LIB_${target_upper}=1)
        t3_target_link_libraries(${lib_name} INTERFACE ${lib_name}_headers)
    endfunction()


    macro(extract_name_path out_name out_path)
        log("${ARGC}")
        log("${ARGV}")
        log("${ARGV0}")
        log("${ARGV1}")
        log("${ARGV2}")
        log("${ARGV3}")
        if (${ARGC} LESS 4)
            set(${out_path} ${CMAKE_CURRENT_LIST_DIR})
        else()
            set(${out_path} ${ARGV3})
        endif()

        if (${ARGC} LESS 3)
            get_filename_component(${out_name} ${out_path} NAME)
        else()
            set(${out_name} ${ARGV2})
        endif()
    endmacro()



    # macro(t3_create_module)
    #     # extract_name_path(lib_name lib_path ${ARGN})
    #     # var(lib_name)
    #     # var(lib_path)

    #     # t3_create_headers_lib(plug_${lib_name})
    #     # t3_create_impl_lib(plug_${lib_name})

    #     t3_create_lib("plugin" ${ARGV})
    #     var(lib_name)
    #     global_add(T3_MODULES ${lib_name})
    #     t3_add_include_paths()
    # endmacro()


    ### ARG0: lib_name, ARG1: lib_src_path
    macro(t3_create_std_lib)
        log("creating std_lib")
        t3_create_lib("t3" ${ARGV})
    endmacro()


    # creates a headers lib and impl lib, optionally with custom sources and lib name
    # ARG0: prefix - prefix for the lib name, i.e. t3, shared, etc. 
    # ARG1 (optional): lib_name - name of the lib. [default: CMAKE_CURRENT_LIST_DIR]
    # ARG2 (optional): lib_src_path - the root src path of the lib. [default: CMAKE_CURRENT_LIST_DIR]
    # ARG3 (optional): impl_sources - list of src files. can also be defined in outer scope. [default: all source files in lib_src_path]
    macro(t3_create_lib prefix)
        # extract_name_path(lib_name lib_src_path ${ARGV})
        
        if (${ARGC} GREATER 3)
            foreach (i IN RANGE 3 ${ARGC})
                list(APPEND impl_sources ${ARGV${i}})
            endforeach()
        endif()

        if (${ARGC} LESS 3)
            set(lib_src_path ${CMAKE_CURRENT_LIST_DIR})
        else()
            set(lib_src_path ${ARGV2})
        endif()

        if (${ARGC} LESS 2)
            get_filename_component(lib_name ${lib_src_path} NAME)
        else()
            set(lib_name ${ARGV1})
        endif()

        set(lib_full_name "${prefix}_${lib_name}")

        var(lib_name)
        var(lib_src_path)
        var(lib_full_name)

        header("CREATING LIB: ${lib_full_name}")

        # if (EXISTS ${lib_src_path}/config.cmake)
        #     log("including ${lib_src_path}/config.cmake")
        #     include(${lib_src_path}/config.cmake)
        # endif()

        # if (COMMAND pre_configure_target)
        #     log("pre-configuring t3_${lib_name}")
        #     pre_configure_target(t3_${lib_name})
        #     unset(pre_configure_target)
        # endif()

        set(headers_lib ${lib_full_name}_headers)
        t3_create_headers_lib(${lib_full_name} ${lib_src_path}/inc)
        # log("creating headers lib: ${headers_lib}")
        # t3_add_library(${headers_lib} INTERFACE)
        # target_include_directories(${headers_lib} ${lib_src_path}/inc)
        if (DEFINED inc_sources)
            log("using custom include sources for lib ${lib_name}: ${inc_sources}")
            t3_target_include_directories(${headers_lib} INTERFACE ${inc_sources})
        endif()

        set(impl_lib ${lib_full_name})
        # log("creating impl lib: ${impl_lib}")
        # t3_add_library(${impl_lib} INTERFACE)

        if (DEFINED impl_sources)
            log("got custom sources for lib: ${lib_name}")
        else()
            log("targeting all source files in ${lib_src_path}")            
            file(GLOB_RECURSE c_sources ${lib_src_path}/*.c)
            file(GLOB_RECURSE asm_sources ${lib_src_path}/*.S)
            list(APPEND impl_sources ${c_sources})
            list(APPEND impl_sources ${asm_sources})
        endif()
        
        # if (EXISTS ${lib_src_path}/sources.cmake)
        # # if (COMMAND get_target_sources)
        #     include(${lib_src_path}/sources.cmake)
        #     # get_target_sources(sources)
        #     log("got custom sources for lib: ${lib_name}")
        # else()
        #     log("targeting all source files in ${lib_src_path}")            
        #     file(GLOB impl_sources ${lib_src_path}/*.c)
        # endif()

        var(impl_sources)
        t3_create_impl_lib(${impl_lib} ${impl_sources})

        # target_sources(${impl_lib} INTERFACE ${sources})

        # string(TOUPPER ${impl_lib} TARGET_UPPER)
        # target_compile_definitions(${impl_lib} INTERFACE LIB_${TARGET_UPPER}=1)
        # target_link_libraries(${impl_lib} INTERFACE ${headers_lib})

        # if (EXISTS ${lib_src_path}/deps.cmake)
        #     log("configuring ${lib_name} dependencies")
        #     include(${lib_src_path}/deps.cmake)
        # else()
        #     warn("no deps.cmake file exists for lib: ${lib_name}")
        # endif()
        
        # if (COMMAND post_configure_target)
        #     post_configure_target(t3_${lib_name})
        # endif()
        
        # unset(lib_name)
        # unset(lib_src_path)
        # unset(headers_lib)
        # unset(impl_lib)
        # unset(impl_sources)

        # set(${out_name} ${lib_name})

        t3_promote_common_scope_vars()
    endmacro()


    function(t3_mirrored_link_libraries TARGET SCOPE)
        if (${ARGC} LESS 3)
            message(FATAL_ERROR "expected a target, scope and at least one dependency")
        endif()
        if (NOT TARGET ${TARGET}_headers)
            message(FATAL_ERROR "${TARGET} does not have headers")
        endif()
        # library should depend on its own header
        # should already be done
        # target_link_libraries(${TARGET} ${SCOPE} ${TARGET}_headers)
        foreach(DEPENDENCY IN LISTS ARGN)
            if (DEPENDENCY MATCHES ".*_headers")
                message(FATAL_ERROR "should not use headers with pico_mirrored_target_link_libraries")
            endif()
            # note, it would be nice to only add the dependency if it exists, but we do
            # not necessarily add libraries in reverse dependency order, so we do this
            # unconditionally, so this function should only be passed dependencies that
            # have headers, or link will fail with a missing library -lfoo_headers
            t3_target_link_libraries(${TARGET}_headers ${SCOPE} ${DEPENDENCY}_headers)
            t3_target_link_libraries(${TARGET} ${SCOPE} ${DEPENDENCY})
        endforeach()
    endfunction()


    function(t3_target_sources target scope)
        log("    targeting src: ${target} ${scope} (${ARGN})")
        target_sources(${target} ${scope} ${ARGN})
    endfunction()

    macro(t3_target_include_directories target scope)
        if (${ARGC} GREATER 2)
            log("${target} including dirs [${scope}]: ${ARGN}")
            target_include_directories(${target} ${scope} ${ARGN})
        endif()
    endmacro()

    
    function(t3_target_source_dir target src_dir scope)
        file(GLOB impl_sources ${src_dir}/*.c)
        t3_target_sources(${target} ${scope} ${impl_sources})
    endfunction()

    
    function(t3_is_defined def out_var)
        get_property(hal_caps GLOBAL PROPERTY HAL_CAPS_ENABLED)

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

if (NOT TARGET _t3_utils_marker)
    add_library(_t3_utils_marker INTERFACE)

    set(SECTION_STACK_DEPTH 0)
    set(SPACER_SIZE "    ")

    macro(calc_spacer)
        set(SPACER "")
        math(EXPR nspace "${SECTION_STACK_DEPTH} - 1")
        foreach(i RANGE ${nspace})
            string(APPEND SPACER "${SPACER_SIZE}")
        endforeach()
    endmacro()

    function(log msg)
        if (DEFINED ENV{LOG_TAG} AND NOT $ENV{LOG_TAG} STREQUAL "")
            string(CONCAT __msg "${SPACER}|[$ENV{LOG_TAG}]  " ${msg})
        else()
            string(CONCAT __msg "${SPACER}||  " ${msg})
        endif()

        message(${__msg})
        unset(__msg)
    endfunction(log)

    function(header)
        if (ARGN)
            message("${SPACER}||************ ${ARGN} **************")
        else()
            message("${SPACER}||************************************************")
        endif()
    endfunction()

    function(set_log_tag tag)
        set(ENV{LOG_TAG} ${tag})
    endfunction()

    function(warn msg)
    if (NOT DEFINED ENV{LOG_TAG})
            set_log_tag("T3")
        endif()

        string(CONCAT __msg "${SPACER}!|== WARNING($ENV{LOG_TAG}) ==|! " ${msg})

        message(WARNING ${__msg})
        unset(__msg)
    endfunction(warn)

    function(error msg)
        if (NOT DEFINED ENV{LOG_TAG})
            set_log_tag("T3")
        endif()
        set(spacer "")
        foreach(i RANGE ${SECTION_STACK_DEPTH})
            string(APPEND spacer "${SPACER_SIZE}")
        endforeach()
        string(CONCAT __msg "${SPACER}!!== ERROR($ENV{LOG_TAG}) ==!! " ${msg})

        message(FATAL_ERROR ${__msg})
        unset(__msg)
    endfunction(error)

    
    set(T3_PROMOTE_COMMON_SCOPE_VARS
        HAL_TARGET
        T3_INCLUDE_DIRS
        T3_LIBS
        T3_SDK_POST_LIST_DIRS
        T3_SDK_POST_LIST_FILES
        T3_CONFIG_HEADER_FILES
        T3_RP2040_CONFIG_HEADER_FILES
        SECTION_STACK_DEPTH
        T3_CONFIGURE_ENV
        T3_ACTIVE_ENV_PATH
    )

    macro(t3_promote_common_scope_vars)
        get_directory_property(hasParent PARENT_DIRECTORY)
        # log("hasParent: ${hasParent}")

        if (hasParent)
            set(IS_TOP_LEVEL_SCOPE 0)
            set(T3_PROMOTE_COMMON_SCOPE_VARS ${T3_PROMOTE_COMMON_SCOPE_VARS} PARENT_SCOPE)
            foreach(VAR IN LISTS T3_PROMOTE_COMMON_SCOPE_VARS)
                SET(${VAR} ${${VAR}} PARENT_SCOPE)
            endforeach()
        else()
            set(IS_TOP_LEVEL_SCOPE 1)
        endif()
    endmacro()

    macro(t3_register_common_scope_var NAME)
        if (NOT ${NAME} IN_LIST T3_PROMOTE_COMMON_SCOPE_VARS)
            log("registering common scope var: ${NAME}")
            list(APPEND T3_PROMOTE_COMMON_SCOPE_VARS ${NAME})
        endif()
    endmacro()

    set(PRINT_VARS 1)

    macro(var var_name)
        if (${ARGC} GREATER 1)
            set(${var_name} ${ARGN})

            if (${ARGC} GREATER 2)
                set(${var_name} ${ARGV1})
            endif()
        endif()

        if (${PRINT_VARS})
            if (${var_name})
                log("${var_name}: ${${var_name}}")
            else()
                warn("VAR [${var_name}] is not defined")
            endif()
        endif()
    endmacro()

    macro(beginsection section_name)
        if (${SECTION_STACK_DEPTH} GREATER 0)
            header()# TODO: make the same length as the prev section name
            message("")
        endif()

        list(APPEND SECTION_STACK ${section_name})
        set(CURRENT_SECTION ${section_name})
        if (DEFINED CMAKE_CURRENT_FUNCTION_LIST_DIR AND NOT ${CMAKE_CURRENT_FUNCTION_LIST_DIR} STREQUAL "")
            set(CURRENT_SECTION_DIR ${CMAKE_CURRENT_FUNCTION_LIST_DIR})
        else()
            set(CURRENT_SECTION_DIR ${CMAKE_CURRENT_LIST_DIR})
        endif()
        list(APPEND SECTION_DIR_STACK ${CURRENT_SECTION_DIR})
        math(EXPR SECTION_STACK_DEPTH "${SECTION_STACK_DEPTH} + 1")

        calc_spacer()
        t3_promote_common_scope_vars()
        header("BEGIN: [${section_name}]")
        set_log_tag("")
        log(${CURRENT_SECTION_DIR})
        set_log_tag(${section_name})
        header()
    endmacro()

    macro(endsection)
        header("END: [${CURRENT_SECTION}]")
        message("")
        math(EXPR SECTION_STACK_DEPTH "${SECTION_STACK_DEPTH} - 1")

        if (${SECTION_STACK_DEPTH} LESS 2)
            unset(SECTION_STACK)
            unset(SECTION_DIR_STACK)
            unset(CURRENT_SECTION)
            unset(CURRENT_SECTION_DIR)
        else()
            list(POP_BACK SECTION_STACK prev_section)
            list(POP_BACK SECTION_DIR_STACK prev_section_dir)
            set(CURRENT_SECTION_DIR ${prev_section_dir})
            set(CURRENT_SECTION ${prev_section})
            calc_spacer()
            header("RESUME: [${CURRENT_SECTION}]")
            set_log_tag("")
            log(${CURRENT_SECTION_DIR})
            set_log_tag(${prev_section})
            header()
        endif()
        
        t3_promote_common_scope_vars()
    endmacro()

    beginsection("T3_UTILS")

    log("registering util functions")
    var(T3_CMAKE_DIR ${CURRENT_SECTION_DIR})




    function(dump_scope_vars)
        header("\n\nSCOPE VARIABLES\n\n")
        get_cmake_property(_variableNames VARIABLES)
        list (SORT _variableNames)
        foreach (_variableName ${_variableNames})
            if (CMAKE_ARGV0)
                unset(MATCHED)
                string(REGEX MATCH ${CMAKE_ARGV0} MATCHED ${_variableName})
                if (NOT MATCHED)
                    continue()
                endif()
            endif()
            message(STATUS "${_variableName}=${${_variableName}}")
        endforeach()
        message("")
    endfunction()


    function(dump_env_vars)
        header("\n\nENV VARIABLES\n\n")
        execute_process(COMMAND "${CMAKE_COMMAND}" "-E" "environment")
        message("")
    endfunction()


    # call add_subdirectory(subdir) unless SKIP_SUBDIR evaluates to true
    macro(t3_add_subdirectory subdir)
        # todo add option to disable skip flag
        string(TOUPPER ${subdir} subdir_upper)
        set(replace_flag SKIP_${subdir_upper})
        if (NOT ${replace_flag})
            log("adding subdirectory: ${subdir}")
            add_subdirectory(${subdir})
        else ()
            message("Not including ${subdir} because ${replace_flag} defined.")
        endif ()
        unset(subdir_upper)
        unset(replace_flag)
        t3_promote_common_scope_vars()
    endmacro()


    function(global_add list_name value)
        get_property(tmp_list GLOBAL PROPERTY ${list_name})
        list(APPEND tmp_list ${value})
        set_property(GLOBAL PROPERTY ${list_name} ${tmp_list})
    endfunction()


    function(global_remove list_name value)
        get_property(tmp_list GLOBAL PROPERTY ${list_name})
        list(REMOVE_ITEM tmp_list ${value})
        set_property(GLOBAL PROPERTY ${list_name} ${tmp_list})
    endfunction()

    function(global_read out_var list_name)
        get_property(${out_var} GLOBAL PROPERTY ${list_name})
    endfunction()


    function(pack var_name)
        set(nargs ${ARGC})
        if (${nargs} EQUAL 1)
            # message("PACKING empty list")
            set(${var_name} ",")
        else()
            foreach(i RANGE 1 ${nargs})
                set(val "${ARGV${i}}")
                string(REPLACE " " "" val "${val}")
                string(REPLACE ";" "" val "${val}")
                string(REPLACE "\n" "" val "${val}")

                if (NOT ${val} EQUAL "")
                    # message("PACKING val: ${val}")
                    if (NOT ${var_name})
                        # ensure we put a wrapper on both ends of the list
                        string(APPEND ${var_name} "${val}")
                    else()
                        string(APPEND ${var_name} ",${val}")
                    endif()
                endif()
            endforeach()
        endif()
        # message("PACKED ${${var_name}}")
        return(PROPAGATE ${var_name})
    endfunction()

    
    function(unpack var_name)
        if (${ARGC} GREATER 1)
            # value is provided separately
            string(REPLACE " " "" ${var_name} "${${ARGV1}}")
        else()
            # value is taken from the output variable
            string(REPLACE " " "" ${var_name} "${${var_name}}")
        endif()

        # string(REPLACE " " "" ${var_name} ${${var_name}})
        string(REPLACE "\n" "" ${var_name} "${${var_name}}")
        string(REPLACE "," ";" ${var_name} "${${var_name}}")
        # message("UNPACKED ${${var_name}}")
        return(PROPAGATE ${var_name})
    endfunction()

    
    function(invoke func_name)
        cmake_language(CALL ${func_name} ${ARGN})
    endfunction()


    macro(t3_init_platform)
        include(${T3_CMAKE_DIR}/${HAL_TARGET}/${HAL_TARGET}_init.cmake)
    endmacro()

    macro(try_exec func_name)
        if (COMMAND ${func_name})
            func_name(${ARGN})
        endif()
    endmacro()

    macro(t3_find_var var_name)
        # log("FINDING VAR: ${var_name}...")

        if(DEFINED ENV{${var_name}})
            # log("FOUND: ENV{${var_name}}: $ENV{${var_name}}")
            set(${var_name} $ENV{${var_name}})
        elseif(DEFINED "${var_name}")
            # log("FOUND: {$var_name}: ${${var_name}}")
            set(ENV{${var_name}} ${${var_name}})
        else()
            log("VAR ${var_name} not found in ENV or CACHE!")
            dump_env_vars()
            dump_scope_vars()
            error("NOT FOUND: [${var_name}] not defined")
        endif()

        # log("ENV[${var_name}]: $ENV{${var_name}}")
        # log("VAR[${var_name}]: ${${var_name}}")
    endmacro()


    macro(props name value) 
        set_property(GLOBAL PROPERTY ${name} ${value})
    endmacro()

    macro(propg name out_value)
        get_property(out_value GLOBAL PROPERTY ${name})
    endmacro()

    macro(t3_option name type)
        set(cfg_full_name CFG_${OPT_TYPE}_${name})
        log("T3_OPT: ${cfg_full_name} (${type}) | def_value: ${ARGV2}")

        if (${ARGC} GREATER 2)
            if ("${type}" STREQUAL "str" OR "${type}" STREQUAL "def")
                var(${cfg_full_name} "${ARGV2}")
            elseif ("${type}" STREQUAL "int")
                var(${cfg_full_name} ${ARGV2})
            elseif ("${type}" STREQUAL "bool" OR "${type}" STREQUAL "def")
                set(${cfg_full_name} ${ARGV2})
                set(init_val ${ARGV2})
            endif()
        endif()
        
        if ("${type}" STREQUAL "bool" OR ("${type}" STREQUAL "def" AND NOT ${ARGV2}))
            if (NOT DEFINED init_val)
                if ("${type}" STREQUAL "bool")
                    # default bool to false
                    set(init_val OFF)
                elseif ("${type}" STREQUAL "def")
                    # default def to ON (defined)
                    set(init_val ON)
                endif()
            endif()

            if (${ARGC} GREATER 3)
                set(desc ${ARGV3})
            else()
                set(desc "(no description)")
            endif()

            option(${cfg_full_name} ${desc} ${init_value})
        endif()
    endmacro()
    
    macro(print_build_vars tag)
        log("BUILD_VARS: ${tag}")

        log("TARGET_FLAGS: ${TARGET_FLAGS}")
        log("CMAKE_C_FLAGS: ${CMAKE_C_FLAGS}")
        log("CMAKE_C_LINK_FLAGS: ${CMAKE_C_LINK_FLAGS}")
        log("CMAKE_CXX_LINK_FLAGS: ${CMAKE_CXX_LINK_FLAGS}")
        log("CMAKE_ASM_COMPILER_ID: ${CMAKE_ASM_COMPILER_ID}")
        log("CMAKE_C_COMPILER_ID: ${CMAKE_C_COMPILER_ID}")
        log("CMAKE_C_LINKER_ID: ${CMAKE_C_COMPILER_ID}")
        log("CMAKE_CXX_COMPILER_ID: ${CMAKE_CXX_COMPILER_ID}")

        # SET(CMAKE_C_LINK_FLAGS "${CMAKE_C_LINK_FLAGS} --info sizes --info totals \
        # --info unused --info veneers -g \
        # --lto -gc-sections,--print-memory-usage"
        # CACHE INTERNAL "" FORCE)

        # var(TARGET_FLAGS)
        # var(CMAKE_C_FLAGS)
        # var(CMAKE_C_LINK_FLAGS)
        # var(CMAKE_CXX_LINK_FLAGS)
        # var(CMAKE_ASM_COMPILER_ID)
    endmacro()

    endsection()
endif()

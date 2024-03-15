if (NOT TARGET _t3_utils_marker)
    add_library(_t3_utils_marker INTERFACE)

    function(set_log_tag tag)
        set(ENV{LOG_TAG} ${tag})
    endfunction()

    function(log msg)
        if (NOT DEFINED ENV{LOG_TAG})
            set_log_tag("T3")
        endif()
        string(CONCAT __msg "  ||== $ENV{LOG_TAG} ==|| " ${msg})
        # set(argv_count ${ARGC})

        # math(EXPR argv_count "${argv_count} - 1" OUTPUT_FORMAT DECIMAL)
        # foreach(i RANGE 1 ${argv_count})
        #     message("argv${i} is ${ARGV${i}}")
        #     string(APPEND __msg ${ARGV${i}})
        # endforeach()

        message(${__msg})
        unset(__msg)
    endfunction()

    log("registering utility functions")

    function(dump_scope_variables)
        message("")
        message("******** SCOPE VARIABLES ********")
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


    function(dump_env_variables)
        message("")
        message("******** ENV VARIABLES ********")
        execute_process(COMMAND "${CMAKE_COMMAND}" "-E" "environment")
        message("")
    endfunction()


    # call add_subdirectory(subdir) unless SKIP_SUBDIR evaluates to true
    function(t3_add_subdirectory subdir)
        # todo add option to disable skip flag
        string(TOUPPER ${subdir} subdir_upper)
        set(replace_flag SKIP_${subdir_upper})
        if (NOT ${replace_flag})
            log("adding subdirectory: ${subdir}")
            add_subdirectory(${subdir})
        else ()
            message("Not including ${subdir} because ${replace_flag} defined.")
        endif ()
        t3_promote_common_scope_vars()
    endfunction()


    # takes dependencies after the target
    function(t3_mirrored_target_link_libraries TARGET SCOPE)
        if (${ARGC} LESS 3)
            message(FATAL_ERROR "expected a target, scope and at least one dependency")
        endif()
        if (NOT TARGET ${TARGET}_headers)
            message(FATAL_ERROR "${TARGET} does not have headers")
        endif()
        # library should depend on its own header
        target_link_libraries(${TARGET} ${SCOPE} ${TARGET}_headers)
        foreach(DEPENDENCY IN LISTS ARGN)
            if (DEPENDENCY MATCHES ".*_headers")
                message(FATAL_ERROR "should not use headers with t3_mirrored_target_link_libraries")
            endif()
            # note, it would be nice to only add the dependency if it exists, but we do
            # not necessarily add libraries in reverse dependency order, so we do this
            # unconditionally, so this function should only be passed dependencies that
            # have headers, or link will fail with a missing library -lfoo_headers
            target_link_libraries(${TARGET}_headers ${SCOPE} ${DEPENDENCY}_headers)
            target_link_libraries(${TARGET} ${SCOPE} ${DEPENDENCY})
        endforeach()
    endfunction()


    function(t3_add_headers_library target)
        if (NOT TARGET ${target}_headers)
            log("adding headers lib: ${target}_headers")
            add_library(${target}_headers INTERFACE)
            
            if (ARGV1)
                set(h_list ${ARGV1})
                log("  adding additional header files: ${h_list}")
            else()
                set(h_list "")
            endif()
            unpack(h_list)
            # list(PREPEND h_list $ENV{T3_SRC_DIR}/core.h)
            # set(src_list $ENV{T3_SRC_DIR}/core.h)
            # if(${ARGC} GREATER 1)
            #     list(APPEND src_list ${ARGV1})
            # endif()
            
            foreach (src IN LISTS h_list)
                log("  adding source file: ${src}")
            endforeach()

            target_sources(${target}_headers INTERFACE ${h_list})
            log("adding include dir: ${CMAKE_CURRENT_LIST_DIR}/include")
            target_include_directories(${target}_headers INTERFACE ${CMAKE_CURRENT_LIST_DIR}/include)
        endif()
    endfunction()


    # create an INTERFACE library named target, and define LIB_TARGET=1 (upper case) as a compile option
    # and make it dependent on a pre-existing corresponding _headers library
    # optional arg NOFLAG will skip the LIB_TARGET definition
    function(t3_add_impl_library target src_list)
        if (NOT TARGET ${target})
            log("adding impl lib: ${target}")
            add_library(${target} INTERFACE)
            string(TOUPPER ${target} TARGET_UPPER)

            # log("ARGC: ${ARGC}")
            # log("ARGV: ${ARGV}")
            # log("ARGV0: ${ARGV0}")
            # log("ARGV1: ${ARGV1}")
            # log("ARGV2: ${ARGV2}")

            unpack(src_list)
            # list(PREPEND src_list $ENV{T3_SRC_DIR}/core.c)
            foreach (src IN LISTS src_list)
                log("  adding source file: ${src}")
            endforeach()
            target_sources(${target} INTERFACE ${src_list})
            target_compile_definitions(${target} INTERFACE LIB_${TARGET_UPPER}=1)

            if (ARGV2)
                set(lib_list ${ARGV2})
                log("adding additional link libs: ${lib_list}")
            else()
                set(src_list "")
            endif()

            unpack(lib_list ${lib_list})
            list(PREPEND lib_list pico_stdlib)
            list(PREPEND lib_list t3_core)
            list(PREPEND lib_list ${target}_headers)
            foreach (lib IN LISTS lib_list)
            log("  adding link lib: ${lib}")
            endforeach()
            target_link_libraries(${target} INTERFACE ${lib_list})
        endif()
    endfunction()

    # create an INTERFACE library named target along with associated header, and define LIB_TARGET=1 (upper case) as a compile option
    # optional arg NOFLAG will skip the LIB_TARGET definition
    function(t3_add_library target)
        add_library(${target}_headers INTERFACE)
        t3_add_impl_library(${target} ${ARGN})
    endfunction()


    macro(t3_promote_common_scope_vars)
        set(T3_PROMOTE_COMMON_SCOPE_VARS ${T3_PROMOTE_COMMON_SCOPE_VARS} PARENT_SCOPE)
        foreach(VAR IN LISTS T3_PROMOTE_COMMON_SCOPE_VARS)
            SET(${VAR} ${${VAR}} PARENT_SCOPE)
        endforeach()
    endmacro()

    macro(t3_register_common_scope_var NAME)
        if (NOT ${NAME} IN_LIST T3_PROMOTE_COMMON_SCOPE_VARS)
            list(APPEND T3_PROMOTE_COMMON_SCOPE_VARS ${NAME})
        endif()
    endmacro()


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
    

    set(T3_PROMOTE_COMMON_SCOPE_VARS
            T3_SRC_DIR
            T3_INCLUDE_DIRS
            T3_SDK_POST_LIST_DIRS
            T3_SDK_POST_LIST_FILES
            T3_CONFIG_HEADER_FILES
            T3_RP2040_CONFIG_HEADER_FILES
    )
endif()


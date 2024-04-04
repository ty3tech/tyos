
if (NOT TARGET _t3_utils_marker)
    add_library(_t3_utils_marker INTERFACE)

    set(CMAKE_VERSION 3.22)
    
    cmake_minimum_required(VERSION ${CMAKE_VERSION})

    include(${CMAKE_CURRENT_LIST_DIR}/configure.cmake)

    function(header name)
        message("\n  ||************ ${name} ************||")
    endfunction()

    function(set_log_tag tag)
        set(ENV{LOG_TAG} ${tag})
    endfunction()

    function(log msg)
        if (NOT DEFINED ENV{LOG_TAG})
            set_log_tag("T3")
        endif()
        string(CONCAT __msg "  ||== $ENV{LOG_TAG} ==|| " ${msg})

        message(${__msg})
        unset(__msg)
    endfunction(log)

    function(warn msg)
    if (NOT DEFINED ENV{LOG_TAG})
            set_log_tag("T3")
        endif()
        string(CONCAT __msg "  !|== WARNING($ENV{LOG_TAG}) ==|! " ${msg})

        message(WARNING ${__msg})
        unset(__msg)
    endfunction(warn)

    function(error msg)
    if (NOT DEFINED ENV{LOG_TAG})
            set_log_tag("T3")
        endif()
        string(CONCAT __msg "  !!== ERROR($ENV{LOG_TAG}) ==!! " ${msg})

        message(FATAL_ERROR ${__msg})
        unset(__msg)
    endfunction(error)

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

endif()

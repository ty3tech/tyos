if (NOT TARGET _t3_utils)
    add_custom_target(_t3_utils)

set(SECTION_STACK_DEPTH 0)
set(SPACER_SIZE "    ")
set(LOG_LEVEL_TRACE 0)
set(LOG_LEVEL_DEBUG 1)
set(LOG_LEVEL_VERBOSE 2)
set(LOG_LEVEL_INFO 3)
set(LOG_LEVEL_NOTICE 4)
set(LOG_LEVEL_WARN 5)
set(LOG_LEVEL_ERROR 6)
set(LOG_LEVEL_FATAL 7)
set(DEFAULT_LOG_LEVEL ${LOG_LEVEL_VERBOSE})
set(LOG_LEVEL ${DEFAULT_LOG_LEVEL})
set(SECTION_LOG_LEVEL ${LOG_LEVEL_NOTICE})
set(VAR_LOG_LEVEL ${LOG_LEVEL_VERBOSE})


macro(set_log_level level)
    if (${level} MATCHES "^[0-9]+$")
        set(LOG_LEVEL ${level})
        message(STATUS "log level set to ${LOG_LEVEL}")
    else()
        if (DEFINED LOG_LEVEL_${level})
            set(LOG_LEVEL ${LOG_LEVEL_${level}})
            message(STATUS "log level set to ${LOG_LEVEL_${level}}")
        else()
            error("invalid log level: ${level}. Valid levels are: 0-7 or TRACE, DEBUG, VERBOSE, INFO, NOTICE, WARN, ERROR, FATAL")
        endif()
    endif()
endmacro()

function(set_log_tag tag)
    set(ENV{LOG_TAG} ${tag})
endfunction()

macro(calc_spacer)
    set(SPACER "")
    math(EXPR nspace "${SECTION_STACK_DEPTH} - 1")
    foreach(i RANGE ${nspace})
        string(APPEND SPACER "${SPACER_SIZE}")
    endforeach()
endmacro()

function(header)
    if (LOG_LEVEL LESS_EQUAL ${SECTION_LOG_LEVEL})
        if (ARGN)
            message("${SPACER}||************ ${ARGN} **************")
        else()
            message("${SPACER}||************************************************")
        endif()
    endif()
endfunction()

# function(log msg)
#     if (DEFINED ENV{LOG_TAG} AND NOT $ENV{LOG_TAG} STREQUAL "")
#         string(CONCAT __msg "${SPACER}|[$ENV{LOG_TAG}]  " ${msg})
#     else()
#         string(CONCAT __msg "${SPACER}||  " ${msg})
#     endif()

#     message(${__msg})
#     unset(__msg)
# endfunction(log)

function(trace msg)
    if (LOG_LEVEL LESS_EQUAL ${LOG_LEVEL_TRACE})
        if (NOT DEFINED ENV{LOG_TAG})
            set_log_tag("T3")
        endif()

        string(CONCAT __msg "${SPACER}>>== TRACE($ENV{LOG_TAG}) ==<< " ${msg})

        message(DEBUG ${__msg})
        unset(__msg)
    endif()
endfunction()

function(debug msg)
    if (LOG_LEVEL LESS_EQUAL ${LOG_LEVEL_DEBUG})
        if (NOT DEFINED ENV{LOG_TAG})
            set_log_tag("T3")
        endif()

        string(CONCAT __msg "${SPACER}>>== DEBUG($ENV{LOG_TAG}) ==<< " ${msg})

        message(DEBUG ${__msg})
        unset(__msg)
    endif()
endfunction()

function(verbose msg)
    if (LOG_LEVEL LESS_EQUAL ${LOG_LEVEL_VERBOSE})
        if (NOT DEFINED ENV{LOG_TAG})
            set_log_tag("T3")
        endif()

        string(CONCAT __msg "${SPACER}>>== VERBOSE($ENV{LOG_TAG}) ==<< " ${msg})

        message(VERBOSE ${__msg})
        unset(__msg)
    endif()
endfunction()

function(info msg)
    if (LOG_LEVEL LESS_EQUAL ${LOG_LEVEL_INFO})
        if (NOT DEFINED ENV{LOG_TAG})
            set_log_tag("T3")
        endif()

        string(CONCAT __msg "${SPACER}>>== INFO($ENV{LOG_TAG}) ==<< " ${msg})

        message(STATUS ${__msg})
        unset(__msg)
    endif()
endfunction()

function(notice msg)
    if (LOG_LEVEL LESS_EQUAL ${LOG_LEVEL_NOTICE})
        if (NOT DEFINED ENV{LOG_TAG})
            set_log_tag("T3")
        endif()

        string(CONCAT __msg "${SPACER}>>== NOTICE($ENV{LOG_TAG}) ==<< " ${msg})

        message(NOTICE ${__msg})
        unset(__msg)
    endif()
endfunction()

function(warn msg)
    if (LOG_LEVEL LESS_EQUAL ${LOG_LEVEL_WARN})
        if (NOT DEFINED ENV{LOG_TAG})
            set_log_tag("T3")
        endif()

        string(CONCAT __msg "${SPACER}!|== WARNING($ENV{LOG_TAG}) ==|! " ${msg})

        message(WARNING ${__msg})
        unset(__msg)
    endif()
endfunction(warn)

function(error msg)
    if (LOG_LEVEL LESS_EQUAL ${LOG_LEVEL_ERROR})
        if (NOT DEFINED ENV{LOG_TAG})
            set_log_tag("T3")
        endif()
        set(spacer "")
        foreach(i RANGE ${SECTION_STACK_DEPTH})
            string(APPEND spacer "${SPACER_SIZE}")
        endforeach()
        string(CONCAT __msg "${SPACER}!!== ERROR($ENV{LOG_TAG}) ==!! " ${msg})

        message(SEND_ERROR ${__msg})
        unset(__msg)
    endif()
endfunction(error)

function(fatal msg)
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
endfunction()

if (DEFINED ENV{LOG_LEVEL})
    set_log_level($ENV{LOG_LEVEL})
endif()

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
    # info("hasParent: ${hasParent}")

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

macro(t3_register_common_scope_vars)
    foreach(var ${ARGN})
        if (NOT ${var} IN_LIST T3_PROMOTE_COMMON_SCOPE_VARS)
            info("registering common scope var: ${var}")
            list(APPEND T3_PROMOTE_COMMON_SCOPE_VARS ${var})
        endif()
    endforeach()
endmacro()

if (NOT DEFINED PRINT_VARS)
    set(PRINT_VARS 0)
endif()

macro(var var_name)
    if (${ARGC} GREATER 1)
        set(${var_name} ${ARGN})
    endif()

    if (LOG_LEVEL LESS_EQUAL ${VAR_LOG_LEVEL})
        if (${PRINT_VARS})
            if (${var_name})
                message("${var_name}: ${${var_name}}")
            else()
                # warn("VAR [${var_name}] is not defined")
            endif()
        endif()
    endif()
endmacro()

macro(env var_name)
    if (${ARGC} GREATER 1)
        set(ENV{${var_name}} ${ARGN})
    endif()

    if (${PRINT_VARS})
        if (DEFINED ENV{${var_name}})
        message("ENV[${var_name}]: $ENV{${var_name}}")
        else()
            # warn("VAR [${var_name}] is not defined")
        endif()
    endif()
endmacro()

macro(envar var_name)
    var(${var_name} ${ARGN})
    env(${var_name} ${ARGN})
endmacro()

macro(temp var_name)
    set(${var_name} ${ARGN})
    list(APPEND __temps ${var_name})

    if (LOG_LEVEL LESS_EQUAL ${VAR_LOG_LEVEL})
        if (${PRINT_VARS})
            if (${var_name})
            message("${var_name}: ${${var_name}}")
            endif()
        endif()
    endif()
endmacro()

macro(clear_temps)
    if (DEFINED __temps)
        foreach(temp_var IN LISTS __temps)
            unset(${temp_var})
        endforeach()
        unset(__temps)
    endif()
endmacro()


macro(beginsection section_name)
    if (LOG_LEVEL LESS_EQUAL ${SECTION_LOG_LEVEL})
        if (${SECTION_STACK_DEPTH} GREATER 0)
            header()# TODO: make the same length as the prev section name
            message("")
        endif()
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

    if (LOG_LEVEL LESS_EQUAL ${SECTION_LOG_LEVEL})
        calc_spacer()
        # t3_promote_common_scope_vars()
        header("BEGIN: [${section_name}]")
        set_log_tag("")
        message(${CURRENT_SECTION_DIR})
        set_log_tag(${section_name})
        header()
    endif()
endmacro()

macro(endsection)
    if (LOG_LEVEL LESS_EQUAL ${SECTION_LOG_LEVEL})
        if (LOG_LEVEL LESS_EQUAL ${SECTION_LOG_LEVEL})
            header("END: [${CURRENT_SECTION}]")
            message("")
        endif()
    endif()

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
        if (LOG_LEVEL LESS_EQUAL ${SECTION_LOG_LEVEL})
            calc_spacer()
            header("RESUME: [${CURRENT_SECTION}]")
            set_log_tag("")
            message(${CURRENT_SECTION_DIR})
            set_log_tag(${prev_section})
            header()
        endif()
    endif()
    
    t3_promote_common_scope_vars()
endmacro()

beginsection("T3_UTILS")

verbose("registering util functions")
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

macro(maybe_set var_name)
    t3_parse_args(
        "CACHE PARENT_SCOPE ENV"
        "VALUE CACHE_TYPE"
        "VALUES"
        "${ARGN}"
        "CACHE_TYPE STRING"
    )

    if (${__CACHE})
        if (DEFINED CACHE{var_name})
            info("CACHE variable ${var_name} already defined")
            return()
        else()
            set(${var_name} ${__VALUE} ${__VALUES} CACHE ${__CACHE_TYPE} FORCE)
            set(OUT_WAS_SET TRUE)
        endif()
    endif()

    if (${__ENV})
        if (DEFINED ENV{var_name})
            info("ENV variable ${var_name} already defined")
            return()
        else()
            set(ENV{${var_name}} ${__VALUE} ${__VALUES})
            set(OUT_WAS_SET TRUE)
        endif()
    endif()

    if (DEFINED ${var_name})
        info("variable ${var_name} already defined")
        return()
    else()
        if (${__PARENT_SCOPE})
            set(${var_name} ${__VALUE} ${__VALUES} PARENT_SCOPE)
        else()
            set(${var_name} ${__VALUE} ${__VALUES})
        endif()
        set(OUT_WAS_SET TRUE)
    endif()

    t3_parse_outs(FALSE "WAS_SET" "" "" "")
endmacro()

# call add_subdirectory(subdir) unless SKIP_SUBDIR evaluates to true
macro(t3_add_subdirectory subdir)
    # todo add option to disable skip flag
    string(TOUPPER ${subdir} subdir_upper)
    set(replace_flag SKIP_${subdir_upper})
    if (NOT ${replace_flag})
        info("adding subdirectory: ${subdir}")
        add_subdirectory(${subdir})
    else ()
        message("Not including ${subdir} because ${replace_flag} defined.")
    endif ()
    unset(subdir_upper)
    unset(replace_flag)
    t3_promote_common_scope_vars()
endmacro()

macro(global_add list_name)
    get_property(tmp_list GLOBAL PROPERTY ${list_name})
    if (NOT tmp_list)
        info("creating global prop ${list_name}")
        define_property(GLOBAL PROPERTY ${list_name})
    endif()
    list(APPEND tmp_list "${ARGN}")
    list(REMOVE_DUPLICATES tmp_list)
    set_property(GLOBAL PROPERTY ${list_name} ${tmp_list})
endmacro()

macro(global_remove list_name)
    get_property(tmp_list GLOBAL PROPERTY ${list_name})
    foreach(value ${ARGN})
        list(REMOVE_ITEM tmp_list ${value})
    endforeach()
    set_property(GLOBAL PROPERTY ${list_name} ${tmp_list})
endmacro()

macro(global_read out_var)
    foreach(list_name ${ARGN})
        get_property(tmp_list GLOBAL PROPERTY ${list_name})
        if (DEFINED tmp_list)
            list(APPEND ${out_var} ${tmp_list})
        endif()
    endforeach()
    
    # get_property(tmp_list GLOBAL PROPERTY ${list_name})
    # set(${out_var} ${tmp_list} PARENT_SCOPE)
endmacro()

macro(global_get name out_var)
    get_property(${out_var} GLOBAL PROPERTY ${name})
endmacro()

macro(global_set name value)
    global_get(${name} tmp_val)
    if (NOT tmp_val)
        info("creating global prop ${name}")
        define_property(GLOBAL PROPERTY ${name})
    endif()
    set_property(GLOBAL PROPERTY ${name} ${value})
endmacro()


# outs("FOUND" "" "" "FOUND ${found}")
function(global_contains search_var list_name)
    get_property(tmp_list GLOBAL PROPERTY ${list_name})
    list(FIND tmp_list "${search_var}" index)
    if (index GREATER -1)
        set(found TRUE)
    else()
        set(found FALSE)
    endif()

    t3_parse_outs(TRUE "FOUND" "" "" "FOUND ${found}")
endfunction()

macro(t3_clear_args)
    set(_clear_vars _options _single_value _multi_value)

    foreach(clear_var IN LISTS _clear_vars)
        if(DEFINED ${clear_var})
            list(APPEND _clear_args ${${clear_var}})
        endif()
    endforeach()

    list(APPEND _clear_vars _args _defaults)
    foreach(clear_var IN LISTS _clear_vars)
        if(DEFINED ${clear_var})
            unset(${clear_var})
        endif()
    endforeach()
    
    if(DEFINED _clear_args)
        foreach(clear_arg IN LISTS _clear_args)
            if(DEFINED __${clear_arg})
                unset(__${clear_arg})
            endif()
        endforeach()
        unset(_clear_args)
    endif()
    unset(_clear_vars)
endmacro()

macro(__t3_find_var out_var def)
    # if we're searching parent scope, set a prefix
    # if (DEFINED set_parent_scope AND ${set_parent_scope})
    if (${set_parent_scope})
        set(__FIND_PREFIX PARENT_SCOPE_)
    else()
        set(__FIND_PREFIX "")
    endif()

    # first look for verbatim variable, or parsed arg
    if(DEFINED ${__FIND_PREFIX}${def})
        set(${out_var} ${${def}})
    elseif(DEFINED ${__FIND_PREFIX}__${def})
        set(${out_var} ${__${def}})
    else()
        # next look for it in lower-case
        string(TOLOWER ${def} def_lower)
        if(DEFINED ${__FIND_PREFIX}${def})
            set(${out_var} ${${def}})
        elseif(DEFINED ${__FIND_PREFIX}__${def})
            set(${out_var} ${${def}})
        else()
            # finally look for it in lower-case
            string(TOUPPER ${def} def_upper)
            if(DEFINED ${__FIND_PREFIX}${def})
                set(${out_var} ${${def}})
            elseif(DEFINED ${__FIND_PREFIX}__${def})
                set(${out_var} ${${def}})
            endif()
        endif()
    endif()
    unset(__FIND_PREFIX)
endmacro()

macro(t3_parse_args options single_value multi_value args defaults)
    # TODO: should be temps?
    set(_options "${ARGV0}")
    set(_single_value "${ARGV1}")
    set(_multi_value "${ARGV2}")
    set(_args "${ARGV3}")
    set(_defaults "${ARGV4}")

    if (_options)
        separate_arguments(_options NATIVE_COMMAND ${_options})
    endif()
    if(_single_value)
        separate_arguments(_single_value NATIVE_COMMAND ${_single_value})
    endif()
    if (_multi_value)
        separate_arguments(_multi_value NATIVE_COMMAND ${_multi_value})
    endif()
    if (_defaults)
        separate_arguments(_defaults NATIVE_COMMAND ${_defaults})
    endif()

    set(_prev_arg "")
    set(_next_def "")

    macro(__check_for_empty_args)
        if (NOT "${_prev_arg}" STREQUAL "")
            if ("${_next_def}" STREQUAL "option")
                # this is fine, options don't have values after
            else()
                # anything else is a problem, means we never found a valid value
                # for the argument. this causes default values to fail since
                # the keyword exists but not a value
                info("found empty arg: ${_prev_arg}")
                list(APPEND _empty_args ${_prev_arg})
            endif()
        endif()
    endmacro()

    foreach (arg ${_args})
        if (arg IN_LIST _options)
            __check_for_empty_args()
            set(_next_def "option")
            set(_prev_arg ${arg})
        elseif(arg IN_LIST _single_value)
            __check_for_empty_args()
            set(_next_def "single")
            set(_prev_arg ${arg})
        elseif(arg IN_LIST _multi_value)
            __check_for_empty_args()
            set(_next_def "multi")
            set(_prev_arg ${arg})
        elseif ("${_next_def}" STREQUAL "option")
            # shouldn't reach here, the next value after an option should
            # be another default keyword, options don't require a value...
            error("t3_parse_args got default option ${_prev_arg} with non-keyword value following it: ${arg}")
        elseif ("${_next_def}" STREQUAL "single")
            set(_prev_arg "")
            set(_next_def "")
        elseif("${_next_def}" STREQUAL "multi")
            if (NOT "${_prev_arg}" STREQUAL "")
                set(_prev_arg "")
            endif()
            # valid multi-value
        else()
            set(_next_def "")
        endif()
    endforeach()

    # make sure the final arg got a value or was an option
    __check_for_empty_args()

    if (NOT "${_empty_args}" STREQUAL "")
        # if we found any empty args remove them before assigning default values
        list(REMOVE_ITEM _args ${_empty_args})
    endif()

    unset(_empty_args)

    set(_prev_arg "")
    set(_next_def "")
    
    foreach (def ${_defaults})
        # keywords trump values so check for them first
        # and if none are present, then see if we have a value to set
        if (def IN_LIST _options)
            if (NOT def IN_LIST ${_args})
                list(APPEND _args ${def})
            endif()
        elseif(def IN_LIST _single_value)
            if (NOT def IN_LIST _args)
                set(_next_def "single")
                set(_prev_arg ${def})
                # list(APPEND _args ${def})
            endif()
        elseif(def IN_LIST _multi_value)
            if (NOT def IN_LIST _args)
                set(_next_def "multi")
                set(_prev_arg ${def})
                # list(APPEND _args ${def})
            endif()
        elseif ("${_next_def}" STREQUAL "single")
            # only add the single arg if the next def is a legit value
            # so we don't end up with an empty arg
            list(APPEND _args ${_prev_arg})
            # insert into args directly after the last def
            # only insert one value then clear the flags
            list(APPEND _args ${def})
            set(_prev_arg "")
            set(_next_def "")
        elseif("${_next_def}" STREQUAL "multi")
            if (NOT "${_prev_arg}" STREQUAL "")
                # only add the multi arg if it has at least one value 
                # so we don't end up with an empty arg
                list(APPEND _args ${_prev_arg})
                set(_prev_arg "")
            endif()
            list(APPEND _args ${def})
            # don't reset the flags so we can insert multiple values
            # until we run into the end or another keyword
        else()
            set(_next_def "")
        endif()
    endforeach()

    unset(_prev_arg)
    unset(_next_def)

    cmake_parse_arguments(_ "${_options}" "${_single_value}" "${_multi_value}" ${_args})

    unset(_options)
    unset(_single_value)
    unset(_multi_value)
    unset(_args)
    unset(_defaults)
endmacro()

macro(__t3_parse_outs outs)
    foreach(out in LISTS outs)
        __t3_find_var(OUT_${out} ${out})

        if (NOT DEFINED OUT_${out})
            # default outs to NOTFOUND? or just leave them undefined?
            set(OUT_${out} NOTFOUND)
        endif()
    endforeach(out in LISTS ARGN)
endmacro()

macro(t3_parse_outs set_parent_scope options single_value multi_value defaults)
    # TODO: should outs be set in parent scope? assume a function?
    set(_options "${options}")
    set(_single_value "${single_value}")
    set(_multi_value "${multi_value}")
    set(_defaults "${defaults}")

    if (_options)
        separate_arguments(_options NATIVE_COMMAND ${_options})
    endif()
    # non-boolean values default to undefined? or NOTFOUND?
    if(_single_value)
        separate_arguments(_single_value NATIVE_COMMAND ${_single_value})
    endif()
    if (_multi_value)
        separate_arguments(_multi_value NATIVE_COMMAND ${_multi_value})
    endif()
    if (_defaults)
        separate_arguments(_defaults NATIVE_COMMAND ${_defaults})
    endif()

    # if ("SET_PARENT_SCOPE" IN_LIST _options)
    #     set(set_parent_scope TRUE)
    # else()
    #     set(set_parent_scope FALSE)
    # endif()

    set(_next_def "")
    set(_cur_var "")
    set(_cur_index 0)
    list(LENGTH _defaults _def_count)

    # use the defaults first to explicitely set the values
    foreach (def ${_defaults})
        # keywords trump values so check for them first
        # and if none are present, then see if we have a value to set
        if (def IN_LIST _options)
            # set options to true if they're in the defaults
            # UNLESS the next default value is a boolean, then use it
            # OR the variable is already set
            set(out_val TRUE)
            math(EXPR _next_index "${_cur_index} + 1")
            if (${_def_count} GREATER ${_next_index})
                # check if there is a next default value, and if so
                # is it a boolean? if so, use it as the flag value
                list(GET _defaults ${_next_index} def_val)
                if ("${def_val}" STREQUAL "TRUE" OR "${def_val}" STREQUAL "FALSE")
                    set(out_val ${def_val})
                endif()
            endif()

            if (${set_parent_scope})
                if (DEFINED PARENT_SCOPE_${def} OR DEFINED PARENT_SCOPE_OUT_${def})
                    # info("variable ${def} is being OVERWRITTEN in parent scope")
                endif()
                set(OUT_${def} ${out_val} PARENT_SCOPE)
            else()
                if (DEFINED ${def} OR DEFINED OUT_${def})
                    # info("variable ${def} is being OVERWRITTEN")
                endif()
                set(OUT_${def} ${out_val})
            endif()
        elseif(def IN_LIST _single_value)
            set(_next_def "single")
            set(_cur_var ${def})
        elseif(${def} IN_LIST _multi_value)
            set(_next_def "multi")
            set(_cur_var ${def})
        elseif ("${_next_def}" STREQUAL "single")
            # insert into args directly after the last def
            # only insert one value then clear the flags
            set(OUT_${_cur_var} ${def})
            if (${set_parent_scope})
                set(OUT_${_cur_var} ${def} PARENT_SCOPE)
            endif()
            set(_next_def "")
            set(_cur_var "")
        elseif("${_next_def}" STREQUAL "multi")
            list(APPEND OUT_${_cur_var} ${def})
            if (${set_parent_scope})
                set(OUT_${_cur_var} ${OUT_${_cur_var}} PARENT_SCOPE)
            endif()
            # don't reset the flags so we can insert multiple values
            # until we run into the end or another keyword
        else()
            set(_next_def "")
            set(_cur_var "")
        endif()

        math(EXPR _cur_index "${_cur_index} + 1")
    endforeach()

    # nested utility function to find a variable
    # TODO: any better way to handle this? or a way to remove temp funcs?
    

    # if values were not explicitely set, look for a local
    # variable that represents them
    if (_options)
        foreach (output IN LISTS _options)
            if(NOT DEFINED OUT_${output})
                __t3_find_var(opt ${output})

                if(DEFINED opt)
                    if (${opt})
                        set(OUT_${output} TRUE)
                    else()
                        set(OUT_${output} FALSE)
                    endif()
                else()
                    # options should always be set, default to false
                    set(OUT_${output} NOTFOUND)
                endif()
            endif()
        endforeach()
    endif()

    if (_single_value)
        foreach (output IN LISTS _single_value)
            if(NOT DEFINED OUT_${output})
                __t3_find_var(OUT_${output} ${output})

                if(NOT DEFINED OUT_${output})
                    set(OUT_${output} NOTFOUND)
                endif()
            endif()
        endforeach()
    endif()

    if (_multi_value)
        foreach (output IN LISTS _multi_value)
            if(NOT DEFINED OUT_${output})
                __t3_find_var(OUT_${output} ${output})

                if(NOT DEFINED OUT_${output})
                    set(OUT_${output} NOTFOUND)
                endif()
            endif()
        endforeach()
    endif()

    unset(_prev_arg)
    unset(_next_def)
    unset(_options)
    unset(_single_value)
    unset(_multi_value)
    unset(_args)
    unset(_defaults)
    unset(set_parent_scope)
endmacro()


macro(arg_default value default)
    if (${__${value}})
        # or just do nothing...
        set(__${value} ${__${value}})
    else()
        set(__${value} ${default})
    endif()
endmacro()

function(range out_var list)
    set(single_values START END)
    
    cmake_parse_arguments(_ "" "${single_values}" "" ${ARGN})

    arg_default(START 1)
    arg_default(END ${ARGC})
    
    foreach(i RANGE ${__START} ${__END})
        list(GET list ${i} item)
        list(APPEND ${out_var} ${item})
    endforeach()
endfunction()

macro(arg_parse)
    arg_range()
endmacro()

macro(arg_range out_var)
    set(single_values START END)
    
    cmake_parse_arguments(_ "" "${single_values}" "" ${ARGN})

    arg_default(START 1)
    arg_default(END ${ARGC})
    
    foreach(i RANGE ${__START} ${__END})
        list(APPEND ${out_var} ${ARGV${i}})
    endforeach()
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


function(unpack var_name packed_args)
    if (${ARGC} GREATER 1)
        # value is provided separately
        string(REPLACE " " "" ${var_name} "${${ARGV1}}")
    else()
        # value is taken from the output variable
        string(REPLACE " " "" ${var_name} "${${var_name}}")
    endif()

    string(REPLACE "," " " packed_args "${packed_args}")
    separate_arguments(unpacked_args NATIVE_COMMAND "${packed_args}")
    set(${var_name} ${unpacked_args} PARENT_SCOPE)

    # # string(REPLACE " " "" ${var_name} ${${var_name}})
    # string(REPLACE "\n" "" ${var_name} "${${var_name}}")
    # string(REPLACE "," ";" ${var_name} "${${var_name}}")
    # # message("UNPACKED ${${var_name}}")
    # return(PROPAGATE ${var_name})
endfunction()

macro(invoke_failure)
    # if we're still in the scope of invoke, set the flag within the current scope
    # otherwise the invoke was a function and we need to set the PARENT_SCOPE
    if ("${CMAKE_CURRENT_FUNCTION}" STREQUAL "${__CURRENT_INVOKE}")
        set(INVOKE_SUCCESS FALSE PARENT_SCOPE)
    else()
        set(INVOKE_SUCCESS FALSE)
    endif()
endmacro()

macro(invoke func_name)
    set(__CURRENT_INVOKE ${func_name})
    info("invoking function: ${func_name} with args ${ARGN}")
    cmake_language(CALL ${func_name} ${ARGN})
    unset(__CURRENT_INVOKE)
endmacro()

macro(t3_init_platform)
    include(${T3_CMAKE_DIR}/${HAL_TARGET}/${HAL_TARGET}_init.cmake)
endmacro()

# outputs:
# INVOKE_SUCCESS
macro(try_invoke func_name)
    unset(INVOKE_SUCCESS)
    unset(OUT_INVOKE_SUCCESS)
    if (COMMAND ${func_name})
        info("executing optional function: ${func_name} with args ${ARGN}")
        invoke(${func_name} ${ARGN})
        t3_parse_outs(FALSE "INVOKE_SUCCESS" "" "" "INVOKE_SUCCESS")
    else()
        info("optional function not found: ${func_name}")
        t3_parse_outs(FALSE "INVOKE_SUCCESS" "" "" "")
    endif()
endmacro()

# outputs:
# INVOKE_SUCCESS
macro(port_invoke func_name)
    info("trying to invoke platform specific func: ${func_name} with args ${ARGN}")
    try_invoke(${HAL_TARGET}_${func_name} ${ARGN})
    # TODO: should we get rid of port_or_t3_invoke and always look for a t3_ fallback function?
endmacro()

macro(port_or_t3_invoke func_name)
    port_invoke(${func_name} ${ARGN})
    if (NOT ${OUT_INVOKE_SUCCESS})
        try_invoke(t3_${func_name} ${ARGN})
        if (NOT ${OUT_INVOKE_SUCCESS})
            error("failed to invoke port or t3 function: ${func_name}")
        endif()
    endif()
endmacro()

macro(t3_find_var var_name)
    # info("FINDING VAR: ${var_name}...")

    if(DEFINED ENV{${var_name}})
        # info("FOUND: ENV{${var_name}}: $ENV{${var_name}}")
        set(${var_name} $ENV{${var_name}})
    elseif(DEFINED "${var_name}")
        # info("FOUND: {$var_name}: ${${var_name}}")
        set(ENV{${var_name}} ${${var_name}})
    else()
        info("VAR ${var_name} not found in ENV or CACHE!")
        dump_env_vars()
        dump_scope_vars()
        error("NOT FOUND: [${var_name}] not defined")
    endif()

    # info("ENV[${var_name}]: $ENV{${var_name}}")
    # info("VAR[${var_name}]: ${${var_name}}")
endmacro()

macro(default_value var_name default_val)
    if (NOT DEFINED ${var_name} OR "${${var_name}}" STREQUAL "")
        set(${var_name} ${default_val})
    endif()
endmacro()

macro(props name value) 
    set_property(GLOBAL PROPERTY ${name} ${value})
endmacro()

macro(propg name out_value)
    get_property(out_value GLOBAL PROPERTY ${name})
endmacro()

macro(t3_option name type)
    set(cfg_full_name CFG_${OPT_TYPE}_${name})
    info("T3_OPT: ${cfg_full_name} (${type}) | def_value: ${ARGV2}")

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

macro(t3_option_set name value)
    set(CFG_${OPT_TYPE}_${name} ${value} CACHE)
endmacro()


macro(print_build_vars tag)
    info("BUILD_VARS: ${tag}")

    info("TARGET_FLAGS: ${TARGET_FLAGS}")
    info("CMAKE_C_FLAGS: ${CMAKE_C_FLAGS}")
    info("CMAKE_C_LINK_FLAGS: ${CMAKE_C_LINK_FLAGS}")
    info("CMAKE_CXX_LINK_FLAGS: ${CMAKE_CXX_LINK_FLAGS}")
    info("CMAKE_ASM_COMPILER_ID: ${CMAKE_ASM_COMPILER_ID}")
    info("CMAKE_C_COMPILER_ID: ${CMAKE_C_COMPILER_ID}")
    info("CMAKE_C_LINKER_ID: ${CMAKE_C_COMPILER_ID}")
    info("CMAKE_CXX_COMPILER_ID: ${CMAKE_CXX_COMPILER_ID}")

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

macro(run_sh file_path)
    # TODO: finish implementing, FILE_PATH should be a path to a shell script, SHELL should be the optional shell (bash by default)
    # ARGS, etc.
    # t3_parse_args(
    #     ""
    #     "FILE_PATH SHELL WORKING_DIRECTORY"
    #     "ARGS"
    #     "${ARGN}"
    #     "SHELL /usr/bin/bash WORKING_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}"
    # )

    set(path ${file_path})

    set(script_dir ${CMAKE_CURRENT_LIST_DIR})
    cmake_path(GET path PARENT_PATH script_dir)

    info("running bash script: ${file_path}")
    info("    args: ${ARGV}")
    info("    cwd: ${script_dir}")
    execute_process(
        COMMAND ${file_path} ${ARGV}
        WORKING_DIRECTORY "${script_dir}"
        OUTPUT_VARIABLE result
        RESULT_VARIABLE ret
        ERROR_VARIABLE err)

    info("shell script finished.")

    if (DEFINED result)
        foreach (line ${result})
            info(${line})
        endforeach()
    endif()
    
    if ((DEFINED ret AND NOT ${ret} EQUAL 0) OR (DEFINED err AND NOT "${err}" STREQUAL ""))
        default_value(ret "[?]")
        default_value(err "(no error msg)")
        warn("run bash script failed with return code: ${ret}\nerror details:\n${err}")
    endif()
endmacro()

# directly run an executable or command
macro(run)
    # TODO: finish implementing, FILE_PATH should be a path to a shell script, SHELL should be the optional shell (bash by default)
    # ARGS, etc.
    # t3_parse_args(
    #     ""
    #     "CMD WORKING_DIRECTORY"
    #     "ARGS"
    #     "${ARGN}"
    #     "WORKING_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}"
    # )
    set(script_dir ${CMAKE_CURRENT_LIST_DIR})

    info("running shell cmd: ${ARGV}")
    info("    cwd: ${script_dir}")
    execute_process(
        COMMAND ${ARGN}
        WORKING_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}
        OUTPUT_VARIABLE result
        RESULT_VARIABLE ret
        ERROR_VARIABLE err)

    info("shell script finished.")

    if (DEFINED result)
        foreach (line ${result})
            info(${line})
        endforeach()
    endif()
    
    if ((DEFINED ret AND NOT ${ret} EQUAL 0) OR (DEFINED err AND NOT "${err}" STREQUAL ""))
        default_value(ret "[?]")
        default_value(err "(no error msg)")
        warn("run shell cmd failed with return code: ${ret}\nerror details:\n${err}")
    endif()
endmacro()

macro(py_cmd cmd_name)
    set(ENV{T3_PY_VENV_PATH} ${T3_PY_VENV_PATH})

    info("running py cmd: ${cmd_name}")
    info("    cmd: ${cmd_name}")
    info("    cwd:    ${T3_PY_TOOLS_PATH}")
    info("    args:   ${ARGN}")

    execute_process(
        COMMAND ${T3_PY_BIN_PATH} ${T3_PY_TOOLS_PATH}/cmd.py ${cmd_name} ${ARGN}
        WORKING_DIRECTORY "${T3_PY_TOOLS_PATH}"
        OUTPUT_VARIABLE output
        RESULT_VARIABLE result
        RESULTS_VARIABLE results
        ERROR_VARIABLE err)

    info("py_cmd ${cmd_name} finished.")

    if (DEFINED output)
        info("py_cmd ${cmd_name} output:")
        foreach (line ${output})
            info(${line})
        endforeach()
    else()
        info("py_cmd ${cmd_name} finished with no output.")
    endif()
    
    if ((DEFINED result AND NOT ${result} EQUAL 0) OR (DEFINED err AND NOT "${err}" STREQUAL ""))
        default_value(result "[?]")
        default_value(err "(no error msg)")
        error("python script failed with return code: ${result}\nerror details:\n${err}")
    endif()
endmacro()

macro(py_cli cmd_name)
    set(ENV{T3_PY_VENV_PATH} ${T3_PY_VENV_PATH})

    info("running py cmd: ${cmd_name}")
    info("    cmd: ${cmd_name}")
    info("    cwd:    ${T3_PY_TOOLS_PATH}")
    info("    args:   ${ARGN}")

    execute_process(
        COMMAND ${T3_TOOLS_PATH}/sh/py_cmd.sh ${cmd_name} ${ARGN}
        WORKING_DIRECTORY "${T3_PY_TOOLS_PATH}"
        OUTPUT_VARIABLE output
        RESULT_VARIABLE result
        RESULTS_VARIABLE results
        ERROR_VARIABLE err)

    info("py_cmd ${cmd_name} finished.")

    if (DEFINED output)
        info("py_cmd ${cmd_name} output:")
        foreach (line ${output})
            info(${line})
        endforeach()
    else()
        info("py_cmd ${cmd_name} finished with no output.")
    endif()
    
    if ((DEFINED result AND NOT ${result} EQUAL 0) OR (DEFINED err AND NOT "${err}" STREQUAL ""))
        default_value(result "[?]")
        default_value(err "(no error msg)")
        error("python script failed with return code: ${result}\nerror details:\n${err}")
    endif()
endmacro()

macro(run_py)
    # if (EXISTS ${ARGV0})
    #     cmake_path(GET path PARENT_PATH ${ARGV0})
    # else()
    #     set(path ${T3_PY_TOOLS_PATH})
    # endif()

    # set(script_dir ${CMAKE_CURRENT_LIST_DIR})
    # cmake_path(GET path PARENT_PATH script_dir)

    set(ENV{T3_PY_VENV_PATH} ${T3_PY_VENV_PATH})

    info("running python: ${T3_PY_BIN_PATH} ${ARGN}")
    info("    script/cmd: ${ARGV0}")
    info("    cwd:    ${T3_PY_TOOLS_PATH}")
    info("    args:   ${ARGN}")
    execute_process(
        COMMAND ${T3_PY_BIN_PATH} ${ARGN}
        WORKING_DIRECTORY "${T3_PY_TOOLS_PATH}"
        OUTPUT_VARIABLE result
        RESULT_VARIABLE ret
        ERROR_VARIABLE err)

    info("python script finished.")

    if (DEFINED result)
        foreach (line ${result})
            info(${line})
        endforeach()
    endif()
    
    if ((DEFINED ret AND NOT ${ret} EQUAL 0) OR (DEFINED err AND NOT "${err}" STREQUAL ""))
        default_value(ret "[?]")
        default_value(err "(no error msg)")
        error("python script failed with return code: ${ret}\nerror details:\n${err}")
    endif()
endmacro()

endsection()

endif()
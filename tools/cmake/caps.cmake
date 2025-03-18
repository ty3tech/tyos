
include(${CMAKE_CURRENT_LIST_DIR}/__generated/caps.out.cmake)



set(CAPS_PREFIXES "HW_" "HAL_" "OS_")

macro (__find type caps_name)
    foreach (prefix IN LISTS CAPS_PREFIXES)
        string(FIND ${caps_name} ${prefix} prefix_index)
        if (NOT ${prefix_index} EQUAL -1)
            set(caps_var ${prefix}${type})
            set(caps_prefix ${prefix})
            break()
        endif()
    endforeach()

    if ("${caps_var}" STREQUAL "")
        foreach (prefix IN LISTS CAPS_PREFIXES)
            global_contains(${prefix}${caps_name} ${prefix}${type})
            if (${OUT_FOUND})
                set(caps_var ${prefix}${type})
                set(caps_prefix ${prefix})
                break()
            endif()
        endforeach()
    endif()

    if ("${caps_var}" STREQUAL "")
        error("invalid CAP: ${caps_name}")
        t3_parse_outs(FALSE "FOUND" "CAPS_VAR" "" "FOUND FALSE")
    else()
        t3_parse_outs(FALSE "FOUND" "CAPS_VAR CAPS_PREFIX" "" "FOUND ${OUT_FOUND} CAPS_VAR ${caps_var} CAPS_PREFIX ${caps_prefix}")
    endif()
    unset(caps_var)
    unset(caps_prefix)
endmacro()

macro (find_caps cap_name)
    __find(CAPS ${cap_name})
endmacro()

macro (find_reqs cap_name)
    __find(REQS ${cap_name})
endmacro()


#### AVAILABLE ####
macro(t3_add_available_hw_caps)
    list(APPEND hw_caps ${ARGN})
    # list(TRANSFORM hw_caps PREPEND "HW_" OUTPUT_VARIABLE hw_caps)
    foreach (hw_cap IN LISTS hw_caps)
        string(FIND ${hw_cap} "HW_" hw_index)
        if(NOT ${hw_index} EQUAL 0)
            string(CONCAT hw_cap "HW_" ${hw_cap})
        endif()
        global_contains(${hw_cap} HW_CAPS)
        if (${OUT_FOUND})
            global_add(HW_CAPS_AVAILABLE ${hw_cap})
        else()
            error("invalid HW_CAP: ${hw_cap}")
        endif()
    endforeach ()
endmacro()



#### REQUIREMENTS ####
function (__add_reqs type)
    foreach(req_name ${ARGN})
        string(FIND ${req_name} ${type} os_index)
        if(NOT ${os_index} EQUAL 0)
            string(CONCAT req_name ${type} ${req_name})
        endif()

        if (DEFINED OUT_REQDEPS)
            list(FIND OUT_REQDEPS ${req_name} index)
        else()
            set(index -1)
        endif()

        if (${index} GREATER -1)
            log("__add_reqs: duplicate dependency detected: req=${req_name}, reqdeps=${OUT_REQDEPS}")
        else()
            find_caps(${req_name})
            if (NOT ${OUT_FOUND})
                error("invalid OS_CAP: ${req_name}")
            else()
                log("added OS_REQS: ${req_name}")
                global_add(OS_REQS ${req_name})

                list(APPEND OUT_REQDEPS ${req_name})
                
                if (DEFINED REQS_${req_name})
                    log("adding OS_REQS ${req_name} dependencies: ${REQS_${req_name}}")

                    foreach(subreq IN LISTS REQS_${req_name})
                        log("adding sub-req: ${subreq}")
                        find_reqs(${subreq})

                        if (${OUT_FOUND})
                            __add_reqs(${OUT_CAPS_PREFIX} ${subreq})
                        else()
                            error("failed to find REQDEP: ${subreq}")
                        endif()
                    endforeach()
                else()
                    log("CAPS_REQ ${req_name} has no dependencies defined in REQS_${req_name}")
                endif()
            endif()
        endif()
    endforeach()

    t3_parse_outs(TRUE "" "" "REQDEPS" "")
endfunction()

macro(t3_add_hw_reqs)
    __add_reqs("HW_" ${ARGN})
    t3_parse_outs(TRUE "" "" "REQDEPS" "")

    # list(APPEND hw_caps ${ARGN})
    # list(TRANSFORM hw_caps PREPEND "HW_" OUTPUT_VARIABLE hw_caps)
    # global_add(HW_REQS ${hw_caps})
    # log("added HW_REQS: ${os_caps}")
    # unset(hw_caps)
endmacro()

macro(t3_has_hw_reqs caps_name)
    string(FIND ${caps_name} "HW_" hw_index)
    if(NOT ${hw_index} EQUAL 0)
        string(CONCAT caps_name "HW_" ${caps_name})
    endif()

    global_contains(${caps_name} HW_REQS)
    t3_parse_outs(FALSE "ENABLED" "" "" "ENABLED ${OUT_FOUND}")
endmacro()

macro(t3_add_hal_reqs)
    __add_reqs("HAL_" ${ARGN})
    t3_parse_outs(TRUE "" "" "REQDEPS" "")

    # list(APPEND hal_caps ${ARGN})
    # list(TRANSFORM hal_caps PREPEND "HAL_" OUTPUT_VARIABLE hal_caps)
    # global_add(HAL_REQS ${hal_caps})
    # log("added HAL_REQS: ${os_caps}")
    # unset(hal_caps)
endmacro()

macro(t3_has_hal_reqs caps_name)
    string(FIND ${caps_name} "HAL_" hal_index)
    if(NOT ${hal_index} EQUAL 0)
        string(CONCAT caps_name "HAL_" ${caps_name})
    endif()

    global_contains(${caps_name} HAL_REQS)
    t3_parse_outs(FALSE "ENABLED" "" "" "ENABLED ${OUT_FOUND}")
endmacro()

function (t3_add_os_reqs)
    __add_reqs("OS_" ${ARGN})
    t3_parse_outs(TRUE "" "" "REQDEPS" "")
endfunction()

function(t3_has_os_reqs caps_name)
    string(FIND ${caps_name} "OS_" os_index)
    if(NOT ${os_index} EQUAL 0)
        string(CONCAT caps_name "OS_" ${caps_name})
    endif()

    global_contains(${caps_name} OS_REQS)
    t3_parse_outs(TRUE "ENABLED" "" "" "ENABLED ${OUT_FOUND}")
endfunction()

macro(t3_has_reqs)
    set(missing_reqs "")

    foreach (caps_name ${ARGN})
        find_reqs(${caps_name})
        if (${OUT_FOUND})
        
        else()
            list(APPEND missing_reqs ${caps_name})
        endif()
        set(caps_var "")

        string(FIND ${caps_name} "HW_" prefix_index)
        if(NOT ${prefix_index} EQUAL -1)
            set(caps_var HW_REQS)
        else()
            string(FIND ${caps_name} "HAL_" prefix_index)
            if(NOT ${prefix_index} EQUAL -1)
                set(caps_var HAL_REQS)
            else()
                string(FIND ${caps_name} "OS_" prefix_index)
                if(NOT ${prefix_index} EQUAL -1)
                    set(caps_var OS_REQS)
                endif()
            endif()
        endif()
    endforeach()

    if (NOT "${missing_reqs}" STREQUAL "")
        error("missing required CAPS: ${missing_reqs}")
        t3_parse_outs(FALSE "FOUND ENABLED" "" "" "FOUND TRUE ENABLED FALSE")
    else()
        t3_parse_outs(FALSE "FOUND ENABLED" "" "" "FOUND TRUE ENABLED TRUE")
    endif()
endmacro()



#  t3_parse_outs("ENABLED" "" "" "ENABLED ${OUT_FOUND}")
macro(t3_has_hw_caps caps_name)
    string(FIND ${caps_name} "HW_" hw_index)
    if(NOT ${hw_index} EQUAL 0)
        string(CONCAT caps_name "HW_" ${caps_name})
    endif()

    global_contains(${caps_name} HW_CAPS_AVAILABLE)
    t3_parse_outs(FALSE "ENABLED" "" "" "ENABLED ${OUT_FOUND}")
endmacro()

#  t3_parse_outs("ENABLED" "" "" "ENABLED ${OUT_FOUND}")
macro(t3_has_hal_caps caps_name)
    string(FIND ${caps_name} "HAL_" hal_index)
    if(NOT ${hal_index} EQUAL 0)
        string(CONCAT caps_name "HAL_" ${caps_name})
    endif()

    global_contains(${caps_name} HAL_CAPS_ENABLED)
    t3_parse_outs(FALSE "ENABLED" "" "" "ENABLED ${OUT_FOUND}")
endmacro()

macro(t3_has_os_caps caps_name)
    string(FIND ${caps_name} "OS_" os_index)
    if(NOT ${os_index} EQUAL 0)
        string(CONCAT caps_name "OS_" ${caps_name})
    endif()

    global_contains(${caps_name} OS_CAPS_ENABLED)
    t3_parse_outs(FALSE "ENABLED" "" "" "ENABLED ${OUT_FOUND}")
endmacro()

macro(t3_has_caps caps_name)
    global_contains(${caps_name} CAPS)
    t3_parse_outs(FALSE "ENABLED" "" "" "ENABLED ${OUT_FOUND}")
endmacro()



macro(t3_verify_cap_reqs)
    t3_parse_args(
        ""
        "REQ"
        "CAPS"
        "${ARGN}"
        ""
    )

    log("processing REQ: ${__REQ}")

    if (DEFINED OUT_SUBREQS)
        list(FIND OUT_SUBREQS ${__REQ} index)
    else()
        set(index -1)
    endif()

    if (${index} GREATER -1)
        log("duplicate dependency detected: req=${__REQ}, subreqs=${OUT_SUBREQS}")
        # error("REQ circular dependency detected: req=${__REQ}, subreqs=${OUT_SUBREQS}")
    else()
        # first ensure it exists in the list of all valid caps
        list(FIND __CAPS ${__REQ} index)

        if(${index} GREATER -1)
            list(APPEND OUT_SUBREQS ${__REQ})

            # chech to see if it has sub-requirements/dependencies
            if (DEFINED REQS_${__REQ})
                log("adding sub-reqs for ${__REQ}: REQS_${__REQ}")

                foreach (subreq IN LISTS REQS_${__REQ})
                    log("adding sub-req: ${subreq}")
                
                    string(FIND ${subreq} "HW_" hw_index)

                    # if the dependency boils down to a hardware capability, 
                    # check if it is enabled/available on the configured target
                    if (${hw_index} EQUAL 0)
                        t3_has_hw_caps(${subreq})

                        if (NOT ${OUT_ENABLED})
                            error("missing required HW_CAP: ${subreq}")
                        else()
                            log("REQ HW_CAP satisfied: ${subreq}")
                        endif()
                    else()
                        t3_verify_cap_reqs(CAPS ${__CAPS} REQ ${subreq})
                    endif()
                endforeach ()
            endif()
        else()
            error("missing or invalid required capability: ${__REQ}")
        endif()
    endif()

    t3_parse_outs(FALSE "" "" "SUBREQS" "")
endmacro()



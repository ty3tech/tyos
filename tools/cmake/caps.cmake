
include(${CMAKE_CURRENT_LIST_DIR}/__generated/caps.out.cmake)


macro(t3_add_hw_caps)
    list(APPEND hw_caps ${ARGN})
    list(TRANSFORM hw_caps PREPEND "HW_" OUTPUT_VARIABLE hw_caps)
    foreach (hw_cap IN LISTS hw_caps)
        global_contains(${hw_cap} HW_CAPS)
        if (${OUT_FOUND})
            global_add(HW_CAPS_AVAILABLE ${hw_cap})
        else()
            error("invalid HW_CAP: ${hw_cap}")
        endif()
    endforeach ()
endmacro()


macro(t3_add_hw_reqs)
    list(APPEND hw_caps ${ARGN})
    list(TRANSFORM hw_caps PREPEND "HW_" OUTPUT_VARIABLE hw_caps)
    global_add(HW_REQS ${hw_caps})
    unset(hw_caps)
endmacro()

macro(t3_add_hal_reqs)
    list(APPEND hal_caps ${ARGN})
    list(TRANSFORM hal_caps PREPEND "HAL_" OUTPUT_VARIABLE hal_caps)
    global_add(HAL_REQS ${hal_caps})
    unset(hal_caps)
endmacro()

macro(t3_add_os_reqs)
    list(APPEND os_caps ${ARGN})
    list(TRANSFORM os_caps PREPEND "OS_" OUTPUT_VARIABLE os_caps)
    global_add(OS_REQS ${os_caps})
    unset(os_caps)
endmacro()


# t3_parse_outs("ENABLED" "" "" "ENABLED ${OUT_FOUND}")
# macro(t3_has_caps)
#     foreach(cap IN LISTS ARGN)
#         string(FIND ${cap} "HW_" index)

#         if (${index} EQUAL 0)
#             t3_has_hw_caps(${cap})
#             if (not ${OUT_ENABLED})
#                 error("missing required HW_CAP: ${cap}")
#                 break()
#             endif()
#         endif()     
#     endforeach()
#     t3_parse_outs(FALSE "ENABLED" "" "" "ENABLED TRUE")
# endmacro()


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
        set(index 0)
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



beginsection("T3_CAPS")

include(${CMAKE_CURRENT_LIST_DIR}/__generated/caps.out.cmake)

macro(t3_add_hw_caps)
    list(TRANSFORM ARGN PREPEND "HW_CAPS_" OUTPUT_VARIABLE HW_CAPS)
    global_add(HW_CAPS_AVAILABLE ${HW_CAPS})
endmacro()

macro(t3_add_hw_reqs)
    list(TRANSFORM ARGN PREPEND "HW_CAPS_" OUTPUT_VARIABLE HW_CAPS)
    global_add(HW_CAPS_REQUIRED ${HW_CAPS})
endmacro()

macro(t3_add_hal_reqs)
    list(TRANSFORM ARGN PREPEND "HAL_CAPS_" OUTPUT_VARIABLE HAL_CAPS)
    global_add(HAL_CAPS_REQUIRED ${HAL_CAPS})
endmacro()

macro(t3_add_os_reqs)
    list(TRANSFORM ARGN PREPEND "OS_CAPS_" OUTPUT_VARIABLE OS_CAPS)
    global_add(OS_REQS_REQUIRED ${OS_CAPS})
endmacro()


macro(t3_has_hw_caps caps_name out_enabled)
    string(CONCAT hw_caps_name "HW_CAPS_" ${caps_name})
    global_contains(${hw_caps_name} HW_CAPS_ENABLED)
    t3_parse_outs(FALSE "ENABLED" "" "" "ENABLED ${OUT_FOUND}")
endmacro()

macro(t3_has_hal_caps caps_name out_enabled)
    string(CONCAT hal_caps_name "HAL_CAPS_" ${caps_name})
    global_contains(${hal_caps_name} HAL_CAPS_ENABLED)
    t3_parse_outs(FALSE "ENABLED" "" "" "ENABLED ${OUT_FOUND}")
endmacro()

macro(t3_has_os_caps caps_name out_enabled)
    string(CONCAT os_caps_name "OS_CAPS_" ${caps_name})
    global_contains(${os_caps_name} OS_CAPS_ENABLED)
    t3_parse_outs(FALSE "ENABLED" "" "" "ENABLED ${OUT_FOUND}")
endmacro()

endsection()

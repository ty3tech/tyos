beginsection("MOD_LVGL")


set(IMPL_SOURCES
    ${CMAKE_CURRENT_LIST_DIR}/module.c
    ${CMAKE_CURRENT_LIST_DIR}/lvglex.c
    ${CMAKE_CURRENT_LIST_DIR}/example1.c
    ${CMAKE_CURRENT_LIST_DIR}/example2.c
)

set(INC_DIRS
    ${CMAKE_CURRENT_LIST_DIR}/inc
)

set(LINK_LIBS
    t3_hal
    t3_core
    t3_sys
    t3_io
    lvgl::lvgl
)

get_filename_component(mod_name ${CMAKE_CURRENT_LIST_DIR} NAME)
if (${mod_name} STREQUAL "src")
    get_filename_component(mod_name ${CMAKE_CURRENT_LIST_DIR}/.. NAME)
endif()

# macro(t3_create_module)
#     t3_parse_args(
#         ""
#         "LIB_PREFIX MOD_NAME MOD_DIR SCOPE INC_SCOPE"
#         "IMPL_SOURCES INC_DIRS LINK_LIBS"
#         "${ARGN}"
#         "LIB_PREFIX t3_module"
#     )
# endmacro

t3_create_module(
    MOD_NAME ${mod_name} 
    MOD_DIR ${CMAKE_CURRENT_LIST_DIR} 
    INC_DIRS ${INC_DIRS}
    LINK_LIBS ${LINK_LIBS} 
    IMPL_SOURCES ${IMPL_SOURCES}
)

endsection()

beginsection("MOD_EXAMPLES_FLASH")


t3_add_hal_reqs(
    FLASH
)

t3_add_os_reqs(
    SYS_MODULES

    IO_BOARD
    IO_STORAGE
)

set(IMPL_SOURCES
    ${CMAKE_CURRENT_LIST_DIR}/module.c
    ${CMAKE_CURRENT_LIST_DIR}/flash.c
)

set(INC_DIRS
    ${CMAKE_CURRENT_LIST_DIR}/inc
)

set(LINK_LIBS
    t3_hal
    t3_core
    t3_sys
    t3_io
)

get_filename_component(mod_name ${CMAKE_CURRENT_LIST_DIR} NAME)
if (${mod_name} STREQUAL "src")
    get_filename_component(mod_name ${CMAKE_CURRENT_LIST_DIR}/.. NAME)
endif()


t3_create_module(
    MOD_NAME ${mod_name} 
    MOD_DIR ${CMAKE_CURRENT_LIST_DIR} 
    INC_DIRS ${INC_DIRS}
    LINK_LIBS ${LINK_LIBS} 
    IMPL_SOURCES ${IMPL_SOURCES}
)

endsection()

beginsection("MOD_CLI_TABLE_TEST")

set(LINK_LIBS
    t3_hal
    t3_core
    t3_sys
    t3_io
)

get_filename_component(mod_name ${CMAKE_CURRENT_LIST_DIR} NAME)

t3_create_module(
    MOD_NAME ${mod_name}
    MOD_DIR ${CMAKE_CURRENT_LIST_DIR}
    LINK_LIBS ${LINK_LIBS}
)

endsection()

beginsection("LIB_NANOPRINTF")


t3_add_defs(NANOPRINTF_IMPLEMENTATION)
# t3_add_defs(NANOPRINTF_VISIBILITY_STATIC)

# t3_create_lib(LIB_PREFIX t3_lib)

t3_create_lib(
    LIB_PREFIX t3_lib
    LIB_NAME nanoprintf
    IMPL_SOURCES 
        ${CMAKE_CURRENT_LIST_DIR}/nanoprintf.c
    INC_DIRS 
        ${CMAKE_CURRENT_LIST_DIR}/inc
)


endsection()
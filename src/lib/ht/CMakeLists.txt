
beginsection("LIB_HT")

set(inc_sources
     ${CMAKE_CURRENT_LIST_DIR}/../__common
)

t3_create_lib(LIB_PREFIX t3_lib
     INC_dirs ${inc_sources}
)
t3_mirrored_link_libraries(${OUT_IMPL_LIB}
    t3_common
)

endsection()
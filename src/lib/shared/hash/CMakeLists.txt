beginsection("T3_SHARED_HASH")


set(impl_sources
    ${CMAKE_CURRENT_LIST_DIR}/hash_common.c
    ${CMAKE_CURRENT_LIST_DIR}/${CFG_USR_IMPL_HASHTABLE}_impl.c
)
set(inc_sources
    ${CMAKE_CURRENT_LIST_DIR}/../../__common
)

t3_create_lib(LIB_PREFIX t3_shared
    INC_dirs ${inc_sources}
)

t3_mirrored_link_libraries(t3_shared_hash
    # t3_lib_hashit 
    t3_common
    t3_lib_ht
)


endsection()
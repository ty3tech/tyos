beginsection("T3_SHARED_HASH")

set(impl_sources
    ${CMAKE_CURRENT_LIST_DIR}/common.c
    ${CMAKE_CURRENT_LIST_DIR}/ht_impl.c
    # ${CMAKE_CURRENT_LIST_DIR}/hashit_impl.c
)
set(inc_sources
     ${CMAKE_CURRENT_LIST_DIR}/../../__common
)

t3_create_std_lib(shared_hash)

t3_mirrored_link_libraries(t3_shared_hash INTERFACE
    # t3_lib_hashit 
    t3_common
    t3_lib_ht
)


endsection()
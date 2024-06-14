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
    t3_lib_ht
)

# t3_gather_includes(${CMAKE_CURRENT_LIST_DIR})

# t3_add_library(t3_shared_fft
#     ${CMAKE_CURRENT_LIST_DIR}/fft.c
# )

# t3_gather_includes(${CMAKE_CURRENT_LIST_DIR})

# target_include_directories(t3_shared_fft PRIVATE ${CMAKE_CURRENT_LIST_DIR}/inc)
# target_include_directories(t3_shared_fft INTERFACE ${CMAKE_CURRENT_LIST_DIR}/inc)

# t3_target_link_libraries(t3_shared_fft
#     t3_core
#     t3_lib_kissfft 
#     t3_lib_pocketfft
# )

endsection()
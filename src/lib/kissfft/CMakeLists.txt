
beginsection("LIB_KISSFFT")
# dump_scope_variables()


t3_create_lib(LIB_PREFIX t3_lib)

# t3_add_library(t3_lib_kissfft
#     ${CMAKE_CURRENT_LIST_DIR}/kiss_fft.c
#     ${CMAKE_CURRENT_LIST_DIR}/kiss_fftr.c
# )

# t3_gather_includes(${CMAKE_CURRENT_LIST_DIR})

# target_include_directories(t3_lib_kissfft PRIVATE ${CMAKE_CURRENT_LIST_DIR}/inc)
# target_include_directories(t3_lib_kissfft INTERFACE ${CMAKE_CURRENT_LIST_DIR}/inc)

# pack(src_list
#     ${CMAKE_CURRENT_LIST_DIR}/kiss_fft.c
#     ${CMAKE_CURRENT_LIST_DIR}/kiss_fftr.c
# )

# t3_add_impl_library(kissfft ${src_list})

# add_library(kissfft
#     ${CMAKE_CURRENT_LIST_DIR}/kiss_fft.c
#     ${CMAKE_CURRENT_LIST_DIR}/kiss_fftr.c
# )

endsection()
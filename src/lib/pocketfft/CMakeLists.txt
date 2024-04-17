beginsection("LIB_POCKETFFT")


t3_create_std_lib(lib_pocketfft)

# t3_add_library(t3_lib_pocketfft
#     ${CMAKE_CURRENT_LIST_DIR}/pocketfft.c
# )

# t3_gather_includes(${CMAKE_CURRENT_LIST_DIR})

# target_include_directories(t3_lib_pocketfft PRIVATE ${CMAKE_CURRENT_LIST_DIR})
# target_include_directories(t3_lib_pocketfft PRIVATE ${CMAKE_CURRENT_LIST_DIR}/inc)
# target_include_directories(t3_lib_pocketfft INTERFACE ${CMAKE_CURRENT_LIST_DIR}/inc)

# pack(src_list
#     ${CMAKE_CURRENT_LIST_DIR}/pocketfft.c
# )

# t3_add_impl_library(pocketfft ${src_list})

endsection()
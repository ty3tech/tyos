
# dump_scope_variables()

# t3_add_headers_library(kissfft)

# pack(src_list
#     ${CMAKE_CURRENT_LIST_DIR}/kiss_fft.c
#     ${CMAKE_CURRENT_LIST_DIR}/kiss_fftr.c
# )

# t3_add_impl_library(kissfft ${src_list})

add_library(kissfft
    ${CMAKE_CURRENT_LIST_DIR}/kiss_fft.c
    ${CMAKE_CURRENT_LIST_DIR}/kiss_fftr.c
)
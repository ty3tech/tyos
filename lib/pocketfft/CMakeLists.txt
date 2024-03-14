t3_add_headers_library(pocketfft)

pack(src_list
    ${CMAKE_CURRENT_LIST_DIR}/pocketfft.c
)

t3_add_impl_library(pocketfft ${src_list})
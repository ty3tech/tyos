pack(h_list)
t3_add_headers_library(t3_fft)

pack(src_list
    ${CMAKE_CURRENT_LIST_DIR}/fft.c
)

pack(lib_list
)

t3_add_impl_library(t3_fft ${src_list} ${lib_list})

t3_mirrored_target_link_libraries(t3_fft INTERFACE kissfft pocketfft)
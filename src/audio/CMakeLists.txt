pack(h_list
    $ENV{T3_SRC_DIR}/devices/io.h
)

t3_add_headers_library(t3_audio ${h_list})


pack(src_list
    ${CMAKE_CURRENT_LIST_DIR}/freq_mon.c
    ${CMAKE_CURRENT_LIST_DIR}/sn76489.c
)
pack(lib_list)

t3_add_impl_library(t3_audio ${src_list} ${lib_list})


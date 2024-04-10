begin_section("LIB_POCKETFFT")

t3_add_library(t3_lib_pocketfft
    ${CMAKE_CURRENT_LIST_DIR}/pocketfft.c
)

target_include_directories(t3_lib_pocketfft PUBLIC ${CMAKE_CURRENT_LIST_DIR}/inc)

# pack(src_list
#     ${CMAKE_CURRENT_LIST_DIR}/pocketfft.c
# )

# t3_add_impl_library(pocketfft ${src_list})

end_section()
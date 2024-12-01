beginsection("LIB_SPECTRUM")


# macro(get_target_sources out_var)
#     list(APPEND ${out_var}
#         stft.c
#         trans.c
#         window.c
#     )
# endmacro()


list(APPEND impl_sources
    ${CMAKE_CURRENT_LIST_DIR}/stft.c
    ${CMAKE_CURRENT_LIST_DIR}/trans.c
    ${CMAKE_CURRENT_LIST_DIR}/window.c
)

t3_create_lib(LIB_PREFIX t3_lib
    IMPL_SOURCES ${impl_sources}
    LINK_LIBS
    t3_shared_fft
    t3_lib_pocketfft 
    t3_lib_kissfft
)

# t3_add_library(t3_lib_spectrum
#     # ${CMAKE_CURRENT_LIST_DIR}/alsa.c
#     # ${CMAKE_CURRENT_LIST_DIR}/cqt.c
#     # ${CMAKE_CURRENT_LIST_DIR}/mmap_file.c
#     # ${CMAKE_CURRENT_LIST_DIR}/pcm.c
#     # ${CMAKE_CURRENT_LIST_DIR}/spectrum.c
#     ${CMAKE_CURRENT_LIST_DIR}/stft.c
#     ${CMAKE_CURRENT_LIST_DIR}/trans.c
#     # ${CMAKE_CURRENT_LIST_DIR}/wav.c
#     ${CMAKE_CURRENT_LIST_DIR}/window.c
# )

# t3_gather_includes(${CMAKE_CURRENT_LIST_DIR})

# target_include_directories(t3_lib_spectrum PRIVATE ${CMAKE_CURRENT_LIST_DIR})
# target_include_directories(t3_lib_spectrum PRIVATE ${CMAKE_CURRENT_LIST_DIR}/inc)
# target_include_directories(t3_lib_spectrum INTERFACE ${CMAKE_CURRENT_LIST_DIR}/inc)


# t3_target_link_libraries(t3_lib_spectrum
#     t3_shared_fft
#     t3_lib_pocketfft 
#     t3_lib_kissfft
# )

endsection()
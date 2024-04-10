begin_section("LIB_SPECTRUM")

t3_add_library(t3_lib_spectrum
    # ${CMAKE_CURRENT_LIST_DIR}/alsa.c
    # ${CMAKE_CURRENT_LIST_DIR}/cqt.c
    # ${CMAKE_CURRENT_LIST_DIR}/mmap_file.c
    # ${CMAKE_CURRENT_LIST_DIR}/pcm.c
    # ${CMAKE_CURRENT_LIST_DIR}/spectrum.c
    ${CMAKE_CURRENT_LIST_DIR}/stft.c
    ${CMAKE_CURRENT_LIST_DIR}/trans.c
    # ${CMAKE_CURRENT_LIST_DIR}/wav.c
    ${CMAKE_CURRENT_LIST_DIR}/window.c
)

target_include_directories(t3_lib_spectrum PUBLIC ${CMAKE_CURRENT_LIST_DIR}/inc)


t3_target_link_libraries(t3_lib_spectrum
    t3_shared_fft
    t3_lib_pocketfft 
    t3_lib_kissfft
)

end_section()
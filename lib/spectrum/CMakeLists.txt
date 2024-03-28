t3_add_library(spectrum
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

t3_target_link_libraries(spectrum 
    t3_fft 
    pocketfft 
    kissfft
)
t3_add_library(t3_fft
    ${CMAKE_CURRENT_LIST_DIR}/fft.c
)

t3_target_link_libraries(t3_fft 
    kissfft 
    pocketfft
)

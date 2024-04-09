begin_section("T3_SHARED_FFT")

t3_add_library(t3_shared_fft
    ${CMAKE_CURRENT_LIST_DIR}/fft.c
)

t3_target_link_libraries(t3_shared_fft PUBLIC
    t3_lib_kissfft 
    t3_lib_pocketfft
)

end_section()
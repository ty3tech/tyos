begin_section("T3_SHARED_FFT")

t3_gather_includes(${CMAKE_CURRENT_LIST_DIR})

t3_add_library(t3_shared_fft
    ${CMAKE_CURRENT_LIST_DIR}/fft.c
)

target_include_directories(t3_shared_fft PUBLIC ${CMAKE_CURRENT_LIST_DIR}/inc)

t3_target_link_libraries(t3_shared_fft
    t3_core
    t3_lib_kissfft 
    t3_lib_pocketfft
)

end_section()
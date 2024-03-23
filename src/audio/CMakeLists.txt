pack(h_list
    # $ENV{T3_SRC_DIR}/include/t3/io.h
    # $ENV{T3_SRC_DIR}/include/t3/pwm.h
)

t3_add_headers_library(t3_audio)

pack(src_list
    ${CMAKE_CURRENT_LIST_DIR}/music.c
    ${CMAKE_CURRENT_LIST_DIR}/sound.c
    ${CMAKE_CURRENT_LIST_DIR}/freq_mon.c
    ${CMAKE_CURRENT_LIST_DIR}/sn76489.c
    ${CMAKE_CURRENT_LIST_DIR}/spectrum.c
    # ${CMAKE_CURRENT_LIST_DIR}/spectrum2.c
    ${CMAKE_CURRENT_LIST_DIR}/playback.c
    ${CMAKE_CURRENT_LIST_DIR}/effects.c
    ${CMAKE_CURRENT_LIST_DIR}/song.c
)
pack(lib_list
    hardware_pwm
    hardware_dma
    pico_sync_sem
    kissfft
    spectrum
)

t3_add_impl_library(t3_audio ${src_list} ${lib_list})

t3_mirrored_target_link_libraries(t3_audio INTERFACE hardware_pwm t3_core t3_io kissfft pocketfft spectrum)


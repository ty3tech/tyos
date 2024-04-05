
t3_add_os_module(music)
t3_add_os_module(sn76489)
t3_add_os_module(sound)
t3_add_os_module(playback)
t3_add_os_module(song)
t3_add_os_module(effects)
t3_add_os_module(spectrum)
t3_add_os_library(audio)

include(deps.cmake)




# t3_target_link_libraries(t3_audio 
#     t3_io 
#     kissfft 
#     pocketfft 
#     spectrum
# )

# t3_target_link_libraries(t3_audio_effects
#     t3_core_log
#     t3_core_math
#     t3_core_plot
#     t3_io_controls
#     t3_audio_playback
# )




# pack(src_list
#     ${CMAKE_CURRENT_LIST_DIR}/music.c
#     ${CMAKE_CURRENT_LIST_DIR}/sound.c
#     ${CMAKE_CURRENT_LIST_DIR}/freq_mon.c
#     ${CMAKE_CURRENT_LIST_DIR}/sn76489.c
#     ${CMAKE_CURRENT_LIST_DIR}/spectrum.c
#     ${CMAKE_CURRENT_LIST_DIR}/playback.c
#     ${CMAKE_CURRENT_LIST_DIR}/effects.c
#     ${CMAKE_CURRENT_LIST_DIR}/song.c
# )
# pack(lib_list
#     kissfft
#     spectrum
# )

# t3_add_impl_library(t3_audio ${src_list} ${lib_list})

# t3_mirrored_target_link_libraries(t3_audio INTERFACE t3_io kissfft pocketfft spectrum)


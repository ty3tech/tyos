add_executable(gtr_pal
        async.c
        main.c
        menu.c
        # analyze_spectrum.c
        # peak_detect.c
        # monitor_freq.c
        # audio_player.c
        gtr_player.c
        )

target_include_directories(gtr_pal INTERFACE ${CMAKE_CURRENT_LIST_DIR})

# pull in common dependencies

target_link_libraries(gtr_pal t3_audio)
target_link_libraries(gtr_pal t3_pico)
    
target_link_libraries(gtr_pal pico_multicore)
target_link_libraries(gtr_pal pico_sync_sem)
target_link_libraries(gtr_pal hardware_dma)

# create map/bin/hex/uf2 file etc.
pico_add_extra_outputs(gtr_pal)

# add url via pico_set_program_url
# example_auto_set_url(gtr_pal)
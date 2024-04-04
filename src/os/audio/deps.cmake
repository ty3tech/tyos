t3_target_link_libraries(t3_audio
    t3_audio_effects
    t3_audio_sound
    t3_audio_freq_mon
    t3_audio_song
    t3_audio_playback
    t3_audio_sn76489
    t3_audio_music
    t3_audio_spectrum
)

t3_target_link_libraries(t3_audio_effects
    t3_core_core
    t3_core_log
    t3_core_math
    t3_audio_music
    t3_audio_playback
    t3_io_controls
)

t3_target_link_libraries(t3_audio_sound
    t3_core_core
    t3_audio_music
    t3_core_time
    t3_audio_sn76489
    t3_core_log
)

t3_target_link_libraries(t3_audio_song
    t3_core_core
    t3_audio_music
    t3_audio_sound
    t3_audio_playback
    t3_core_rand
    t3_core_log
)

t3_target_link_libraries(t3_audio_playback
    t3_core_core
    t3_core_events
    t3_audio_sound
    t3_core_math
    t3_core_log
)

t3_target_link_libraries(t3_audio_sn76489
    t3_core_core
    t3_io_pins
    t3_io_pwm
    t3_io_sn74595
    t3_core_time
    t3_core_math
)

t3_target_link_libraries(t3_audio_music
    t3_core_core
    t3_core_time
    t3_core_math
    t3_core_rand
    t3_core_log
)

t3_target_link_libraries(t3_audio_spectrum
    t3_core_core
    t3_core_math
    t3_shared_fft
    t3_lib_spectrum_trans
    t3_lib_kiss_fft
    t3_lib_kiss_fftr
    t3_lib_pocketfft
    t3_core_log
)


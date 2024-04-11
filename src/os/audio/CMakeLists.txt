

beginsection("T3_AUDIO")

t3_create_std_lib()

t3_mirrored_link_libraries(t3_audio INTERFACE
    t3_hal
    t3_core
    t3_io
    t3_shared_fft
    t3_lib_spectrum
)

# t3_add_os_module(music)
# t3_add_os_module(sn76489)
# t3_add_os_module(sound)
# t3_add_os_module(playback)
# t3_add_os_module(song)
# t3_add_os_module(effects)
# t3_add_os_module(spectrum)
# t3_add_os_library(audio)

# include(deps.cmake)

endsection()


beginsection("T3_AUDIO")

t3_create_std_lib()

t3_mirrored_link_libraries(t3_audio INTERFACE
    t3_hal
    t3_core
    t3_io
    t3_shared_fft
)

endsection()
beginsection("T3_NET")

t3_create_std_lib()

t3_mirrored_link_libraries(t3_net INTERFACE
    t3_hal
    t3_core
    t3_io
)


endsection()
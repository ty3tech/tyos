

beginsection("T3_GUI")

t3_create_std_lib()

t3_mirrored_link_libraries(t3_gui INTERFACE
    t3_hal
    t3_core
    t3_io
)

endsection()
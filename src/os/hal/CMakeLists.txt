beginsection("T3_HAL")

t3_create_std_lib()

t3_mirrored_link_libraries(t3_hal INTERFACE
    t3_common
)

endsection()
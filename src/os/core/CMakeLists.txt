
beginsection("T3_CORE")

set(reqs_atomic ATOMIC)

t3_create_lib()
t3_mirrored_link_libraries(t3_core
    t3_common
)

endsection()
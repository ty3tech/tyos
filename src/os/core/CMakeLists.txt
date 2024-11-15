
beginsection("T3_CORE")

set(reqs_atomic ATOMIC)

t3_create_lib(
    LINK_LIBS
    t3_common
    t3_lib_nanoprintf
)

endsection()
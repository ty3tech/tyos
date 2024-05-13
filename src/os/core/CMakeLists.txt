
beginsection("T3_CORE")

t3_create_std_lib()
t3_mirrored_link_libraries(t3_core INTERFACE
    t3_lib_binn
    t3_shared_hash
)


# t3_add_os_module(core)
# t3_add_os_module(math)
# t3_add_os_module(events)
# t3_add_os_module(time)
# t3_add_os_module(log)
# t3_add_os_module(rand)
# t3_add_os_module(plot)
# t3_add_os_library(core)

# include(deps.cmake)

endsection()
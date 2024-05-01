beginsection("T3_SYS")

t3_create_std_lib()
t3_target_source_dir(t3_sys ${CMAKE_CURRENT_SOURCE_DIR}/messages INTERFACE)
t3_mirrored_link_libraries(t3_sys INTERFACE
    t3_hal
    t3_core
    t3_io
    t3_lib_hashit
)



# t3_add_os_module(modules)
# t3_add_os_library(sys)



# include(deps.cmake)

endsection()
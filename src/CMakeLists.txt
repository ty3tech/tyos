begin_section("T3_SRC")

include(target.cmake)
include(configure.cmake)

t3_add_subdirectory(lib)
t3_add_subdirectory(os)
t3_add_subdirectory(ports)

end_section()

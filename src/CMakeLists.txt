begin_section("T3_SRC")

include(target.cmake)
include(configure.cmake)
include(execute.cmake)

set(HAL_LIB_NAME "t3_${HAL_TARGET}")

t3_add_subdirectory(lib)
t3_add_subdirectory(os)
t3_add_subdirectory(ports)

t3_target_link_libraries(gtrpal
    ${HAL_LIB_NAME}
)

end_section()

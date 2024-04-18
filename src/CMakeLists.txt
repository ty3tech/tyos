# add_subdirectory(example)
# return()

beginsection("T3_SRC")

include(target.cmake)
include(configure.cmake)
include(execute.cmake)

set(HAL_LIB_NAME "t3_${HAL_TARGET}")
t3_add_board_specs("HAL_SYS_INCLUDE=\"t3/${HAL_TARGET}/sys.h\"")

t3_add_subdirectory(lib)
t3_add_subdirectory(os)

if (COMMAND t3_init_toolchain)
    t3_init_toolchain()
endif()

# create main executable
t3_add_os_executable(gtrpal
    main.c
)

# target_include_directories(gtrpal PRIVATE ${CMAKE_CURRENT_LIST_DIR})

t3_add_subdirectory(ports)

t3_target_link_libraries(gtrpal PRIVATE
    t3_hal
    t3_core
    t3_io
    t3_audio
    t3_sys
    ${HAL_LIB_NAME}
)

t3_configure_all()

endsection()

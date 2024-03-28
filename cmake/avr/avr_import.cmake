# if (NOT TARGET _t3_avr_marker)
#     add_library(_t3_avr_marker INTERFACE)

#     set_log_tag("AVR")
    
#     if (NOT DEFINED ENV{AVR_LIBC_PATH})
#         log("FATAL_ERROR: AVR_LIBC_PATH not found in ENV, ensure it is added first")
#         return()
#     endif()

#     project(avr_libc C CXX ASM)

#     SET(AVR_INCLUDE $ENV{AVR_LIBC_PATH}/include)

#     log("creating avr_stdlib")
#     log("importing from ${AVR_INCLUDE}")
#     add_library(avr_stdlib INTERFACE)
#     target_sources(avr_stdlib INTERFACE
#         ${AVR_INCLUDE}/alloca.h
#         ${AVR_INCLUDE}/assert.h
#         ${AVR_INCLUDE}/ctype.h
#         ${AVR_INCLUDE}/errno.h
#         ${AVR_INCLUDE}/fcntl.h
#         ${AVR_INCLUDE}/inttypes.h
#         ${AVR_INCLUDE}/locale.h
#         ${AVR_INCLUDE}/math.h
#         ${AVR_INCLUDE}/setjmp.h
#         ${AVR_INCLUDE}/signal.h
#         ${AVR_INCLUDE}/stdfix-avrlibc.h
#         ${AVR_INCLUDE}/stdint.h
#         ${AVR_INCLUDE}/stdio.h
#         ${AVR_INCLUDE}/stdlib.h
#         ${AVR_INCLUDE}/string.h
#         ${AVR_INCLUDE}/time.h
#         ${AVR_INCLUDE}/unistd.h
#     )
#     target_include_directories(avr_stdlib INTERFACE ${AVR_INCLUDE}/sys)

#     log("creating avr_io")
#     add_library(avr_io INTERFACE)
#     target_include_directories(avr_io INTERFACE ${AVR_INCLUDE}/avr)
#     target_link_libraries(avr_io INTERFACE avr_stdlib)

#     log("creating avr_util")
#     add_library(avr_util INTERFACE)
#     target_include_directories(avr_util INTERFACE ${AVR_INCLUDE}/util)
#     target_link_libraries(avr_util INTERFACE avr_io)

#     log("creating avr_compat")
#     add_library(avr_compat INTERFACE)
#     target_include_directories(avr_compat INTERFACE ${AVR_INCLUDE}/compat)
#     target_link_libraries(avr_compat INTERFACE avr_util)
    
# endif()
beginsection("ESP32_INIT")


macro(esp32_include_hal_caps)
    if (NOT DEFINED T3_HAL_PATH)
        error("T3_HAL_PATH is not defined!")
    endif()

    log("ADDING ESP32 HAL_CAPS from: ${T3_HAL_PATH}")
    
    t3_include_hal_caps(
        ${T3_HAL_PATH}/boards/esp32_caps.cmake
        ${T3_HAL_PATH}/boards/${PORT_BOARD}_caps.cmake
    )
endmacro()

macro(esp32_init_toolchain)
    include(${T3_PORT_SDK_PATH}/tools/cmake/toolchain-${IDF_TARGET}.cmake)

    # This is used to fix the paths of the ESP32 compiler tools
    # it will prepend the IDF_BIN_PATH to the compiler tools making them absolute
    # since it's more difficult to inject these paths into the environment before cmake
    set(CMAKE_C_COMPILER ${IDF_BIN_PATH}/${CMAKE_C_COMPILER})
    set(CMAKE_CXX_COMPILER ${IDF_BIN_PATH}/${CMAKE_CXX_COMPILER})
    set(CMAKE_ASM_COMPILER ${IDF_BIN_PATH}/${CMAKE_ASM_COMPILER})
    set(_CMAKE_TOOLCHAIN_PREFIX ${IDF_BIN_PATH}/${_CMAKE_TOOLCHAIN_PREFIX})
    
    set(CMAKE_TOOLCHAIN_PREFIX ${_CMAKE_TOOLCHAIN_PREFIX})

    t3_register_common_scope_vars(
        CMAKE_SYSTEM_NAME
        CMAKE_C_COMPILER
        CMAKE_CXX_COMPILER
        CMAKE_ASM_COMPILER
        CMAKE_TOOLCHAIN_PREFIX
        CMAKE_C_FLAGS
        CMAKE_CXX_FLAGS
        CMAKE_ASM_FLAGS
        CMAKE_C_LINK_FLAGS
    )
endmacro()

function(port_get_part_number output_var token_count sep)
    set(temp_var "")
    if (NOT DEFINED sep)
        set(sep "")
    endif()

    if (token_count GREATER 0)
        string(APPEND temp_var "${PORT_BRAND}")
    endif()
    if (token_count GREATER 1)
        string(APPEND temp_var "${sep}${PORT_MCU}")
    endif()
    if (token_count GREATER 2)
        string(APPEND temp_var "${sep}${PORT_BOARD}")
    endif()
    if (token_count GREATER 3)
        string(APPEND temp_var "${sep}${PORT_SERIES}")
    endif()
    if (token_count GREATER 4)
        string(APPEND temp_var "${sep}${PORT_OPTIONS}")
    endif()

    if (ARGN)
        string(APPEND temp_var "${sep}${ARGN}")
    endif()

    set(${output_var} ${temp_var} PARENT_SCOPE)
endfunction()

macro(port_parse_part_num part_num)
    log("parsing ESP32 part_num: ${part_num}")
    # TODO: error checking

    string(REPLACE "_" " " token_str ${part_num})
    separate_arguments(tokens ${token_str} NATIVE_COMMAND)
    list(LENGTH tokens token_count)
    list(GET tokens 0 PORT_BRAND)
    list(GET tokens 1 PORT_MCU)
    if (token_count GREATER 2)
        list(GET tokens 2 PORT_BOARD)
    else()
        set(PORT_BOARD ${PORT_MCU})
    endif()
    if (token_count GREATER 3)
        list(GET tokens 3 PORT_SERIES)
    else()
        set(PORT_SERIES "0")
    endif()
    if (token_count GREATER 4)
        list(GET tokens 4 PORT_OPTIONS)
    else()
        set(PORT_OPTIONS "0")
    endif()

    var(PORT_BRAND)
    var(PORT_MCU)
    var(PORT_BOARD)
    var(PORT_SERIES)
    var(PORT_OPTIONS)

    var(HAL_TARGET ${PORT_BRAND})

    port_get_part_number(idf_target 2 "")
    set(IDF_TARGET ${idf_target})
    set(ENV{IDF_TARGET} ${idf_target})
    
    t3_promote_common_scope_vars()
endmacro()


macro(esp32_find_python)
    set(env_root "${IDF_TOOLS_PATH}/python_env/")
    FILE(GLOB env_dirs LIST_DIRECTORIES true ${env_root}*)
    list(SORT env_dirs)
    list(REVERSE env_dirs)
    foreach(dir ${env_dirs})
        if(EXISTS "${dir}/bin/python")
            log("Found ESP32 python env: ${dir}/bin/python")
            set(ENV{IDF_PYTHON_ENV_PATH} ${dir})
            set(PYTHON "${dir}/bin/python")
            break()
        endif()
    endforeach()

    if (NOT DEFINED PYTHON)
        error("ESP32 python env not found")
    endif()
endmacro()

function(esp32_include_hal_caps)
    t3_include_hal_caps(${T3_PORT_PATH}/esp32_caps.cmake)
    port_get_part_number(part_num 2 "_")

    foreach(i RANGE 2 5)
        port_get_part_number(part_num ${i} "_")
        log("looking for board caps: ${part_num}")
        t3_include_hal_caps(${T3_PORT_PATH}/boards/${part_num}.cmake)
    endforeach()
endfunction()

# function(esp32_target_sources target)
#     if ("${target}" STREQUAL "${T3_EXE_LIB_NAME}")
#         list(APPEND ENV{T3_ESP32_EXE_SOURCES} ${ARGN})
#     elseif ("${target}" STREQUAL "${HAL_LIB_NAME}")
#         list(APPEND ENV{T3_ESP32_SOURCES} ${ARGN})
#     else()
#         invoke_failure()
#     endif()
#     #     t3_target_sources(${T3_EXE_LIB_NAME} PRIVATE ${T3_PORT_PATH}/main.c)
# endfunction()

# macro(esp32_init_toolchain)
#     # t3_add_library(${T3_EXE_LIB_NAME} SCOPE STATIC ${ARGN})
#     # t3_mirrored_link_libraries(${T3_EXE_LIB_NAME}
#     #     LINK_SCOPE PUBLIC
#     #     LIBS
#     #     t3_common
#     #     t3_hal
#     #     t3_core
#     #     t3_io
#     #     t3_sys
#     #     t3_ic
#     # )
# endmacro()

# macro(esp32_config_project)
#     # include(${T3_PORT_PATH}/esp32_build_idf.cmake)
#     # set(T3_EXE_LIB_NAME ${T3_EXE_LIB_NAME}.elf PARENT_SCOPE)
# endmacro()

# function(esp32_link_exe exe_target)
#     # use the no specification signature for the exe
#     log("linking exe ${exe_target} to libs: ${ARGN}")
#     target_link_libraries(${exe_target} ${LIB_TARGET_SCOPE} ${ARGN})
# endfunction()

function(esp32_config_exe exe_target)
    # target_link_libraries(${exe_target}.elf idf::newlib)
    
    if (TARGET __idf_main)
        global_read(env_sources T3_ENV_SOURCES)

        if (DEFINED env_sources AND NOT "${env_sources}" STREQUAL "")
            target_sources(__idf_main PRIVATE ${env_sources})
        endif()
    endif()
endfunction()

# function(esp32_add_os_executable target)
#     # exe is handled by esp-idf sdk
#     # create a facade exe lib to contain any extra sources or defs that the exe would have
#     # then link the real exe to the facade lib
#     t3_add_library(${target} FORCE SCOPE STATIC SOURCES ${ARGN})
#     global_read(env_sources T3_ENV_SOURCES)
#     target_sources(${target} PRIVATE ${env_sources})

#     if (${T3_SEPARATE_LIBS})
#         t3_mirrored_link_libraries(${target}
#             LINK_SCOPE PRIVATE
#             LIBS
#             t3_common
#             t3_hal
#             t3_core
#             t3_io
#             t3_sys
#             t3_ic
#         )
#     else()
#         global_read(sources T3_COMBINED_SOURCES)
#         global_read(inc_dirs T3_INCLUDE_PATHS)
#         beginsection("GTRPAL_COMBINED_LIB")
#         log("adding sources to combined lib: \n${sources}")
#         target_sources(${target} PRIVATE ${sources})

#         if (${CREATE_HEADERS_LIB})
#             log("creating exe headers lib ${target}_headers with include dirs: \n${inc_dirs}")
#             t3_create_headers_lib(${target}_headers FORCE SCOPE INTERFACE INC_DIRS ${inc_dirs})
#         else()
#             log("adding inc_dirs to combined lib: \n${inc_dirs}")
#             target_include_directories(${target} PUBLIC ${inc_dirs})
#         endif()
        
#         endsection()
#     endif()

#     # global_add(T3_LIBS ${target_name})

#     # log("linking all os libs to t3_esp32")
#     # include(${T3_PORT_PATH}/src/reqs.cmake)
    
#     # foreach(lib IN LISTS T3_LINK_LIBS)
#     #     log("linking ${lib} to t3_esp32")
#     #     t3_target_link_libraries(${lib} 
#     #         LINK_SCOPE PUBLIC 
#     #         LIBS idf::t3_esp32
#     #     )
#     # endforeach()

#     # t3_target_link_libraries(${target_name} SCOPE ${EXE_LINK_SCOPE} LIBS t3_esp32)

#     # global_read(components IDF_COMPONENTS)
#     # list(TRANSFORM components PREPEND idf:: OUTPUT_VARIABLE idf_components)
#     # t3_target_link_libraries(${exe_target} SCOPE ${EXE_LINK_SCOPE} LIBS ${idf_components})
# endfunction()

# function(esp32_build_exe exe_target)
    # global_read(components IDF_COMPONENTS)
    # list(TRANSFORM components PREPEND idf:: OUTPUT_VARIABLE idf_components)
    # log("linking exe ${exe_target} to idf components:: ${idf_components}")
    
    # t3_target_link_libraries(${exe_target} SCOPE ${EXE_LINK_SCOPE} LIBS ${idf_components})

    # # foreach(component IN LISTS components)
    # #     log("linking exe ${exe_target} to idf::${component}")
    # #     target_link_libraries(${exe_target} LIBS idf::${component})
    # # endforeach()
    # idf_build_executable(${exe_target})
# endfunction()

# function(esp32_target_link_libraries target)
#     if ("${target}" STREQUAL "${T3_EXE_LIB_NAME}")
#         t3_target_link_libraries(${ARGV})
#     else()
#         invoke_failure()
#     endif()

# endfunction()



# function(esp32_post_build)
#     # include(${T3_PORT_PATH}/esp32_build_idf.cmake)
#     # target_link_libraries(t3_hal PUBLIC idf::t3_esp)
# endfunction()

global_add(IDF_COMPONENTS
    newlib
    esptool_py
    esp_driver_gpio
)
list(APPEND ENV{T3_ESP32_COMPONENTS}
    newlib
    esptool_py
    esp_driver_gpio
)

# set(T3_EXE_LIB_NAME __idf_main)

port_parse_part_num(${HAL_BOARD})
port_get_part_number(IDF_TARGET 2 "")

var(CMAKE_C_STANDARD_REQUIRED ON)
var(CMAKE_C_EXTENSIONS ON)

set(PORT_CONFIG_PATH ${T3_PORT_PATH}/src/components/t3_esp32/inc/t3/esp32/config.h)

envar(T3_PORT_SDK_PATH ${T3_PORT_PATH}/sdk)
envar(IDF_PATH ${T3_PORT_PATH}/sdk)
envar(T3_PORT_SDK_TOOLS_PATH ${T3_PORT_PATH}/sdk_tools)
envar(IDF_TOOLS_PATH ${T3_PORT_PATH}/sdk_tools)
envar(IDF_BIN_PATH ${T3_PORT_PATH}/compilers/bin)

# takes all the compiler tools and flattens them into a simple dir structure that can be referenced
if(NOT EXISTS ${IDF_BIN_PATH})
    log("creating esp32 compilers structure")
    run_py(${T3_TOOLS_PATH}/py/esp32/esp32_prepare_bin.py)
endif()
esp32_init_toolchain()
run_sh(${T3_PORT_PATH}/setup_toolchain.sh)

#locate the python venv for the ESP32
esp32_find_python()


endsection()
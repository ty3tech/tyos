beginsection("ESP32_INIT")


macro(esp32_include_hal_caps)
    if (NOT DEFINED T3_PORT_PATH)
        error("T3_PORT_PATH is not defined!")
    endif()

    info("ADDING ESP32 HAL_CAPS from: ${T3_PORT_PATH}")
    
    t3_include_hal_caps(
        ${T3_PORT_PATH}/boards/esp32_caps.cmake
        ${T3_PORT_PATH}/boards/${PORT_BOARD}_caps.cmake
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
    info("parsing ESP32 part_num: ${part_num}")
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
            info("Found ESP32 python env: ${dir}/bin/python")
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
        info("looking for board caps: ${part_num}")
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
#     info("linking exe ${exe_target} to libs: ${ARGN}")
#     target_link_libraries(${exe_target} ${LIB_TARGET_SCOPE} ${ARGN})
# endfunction()

function(esp32_pre_config_exe exe_target)
    # target_link_libraries(${exe_target}.elf idf::newlib)
    
    if (TARGET __idf_main)
        global_read(env_sources T3_ENV_SOURCES)

        if (DEFINED env_sources AND NOT "${env_sources}" STREQUAL "")
            target_sources(__idf_main PRIVATE ${env_sources})
        endif()
    endif()
endfunction()

function(esp32_add_os_executable target)
    # strip out main.c from the sources since we will add it directly to the esp-idf main
    t3_add_os_executable(${target})
endfunction()

# function(esp32_build_exe exe_target)
    # global_read(components IDF_COMPONENTS)
    # list(TRANSFORM components PREPEND idf:: OUTPUT_VARIABLE idf_components)
    # info("linking exe ${exe_target} to idf components:: ${idf_components}")
    
    # t3_target_link_libraries(${exe_target} SCOPE ${EXE_LINK_SCOPE} LIBS ${idf_components})

    # # foreach(component IN LISTS components)
    # #     info("linking exe ${exe_target} to idf::${component}")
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



set(CREATE_HEADERS_LIB FALSE)
set(HEADERS_TRGT_SCOPE INTERFACE)
set(HEADERS_INC_SCOPE INTERFACE)
set(HEADERS_DEF_SCOPE INTERFACE)
set(HEADERS_LINK_SCOPE INTERFACE)

set(LIB_TRGT_SCOPE INTERFACE)
set(LIB_LINK_SCOPE INTERFACE)
set(LIB_INC_SCOPE INTERFACE)
set(LIB_SRC_SCOPE INTERFACE)
set(LIB_DEF_SCOPE INTERFACE)

set(EXE_TRGT_SCOPE EXE)
set(EXE_LINK_SCOPE PUBLIC)
set(EXE_INC_SCOPE PUBLIC)
set(EXE_SRC_SCOPE PRIVATE)
set(EXE_DEF_SCOPE PUBLIC)

set(T3_SEPARATE_LIBS FALSE)
set(T3_STATIC_LIB TRUE)
set(T3_OUTPUT_SRC TRUE)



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
    info("creating esp32 compilers structure")
    run_py(${T3_PY_TOOLS_PATH}/esp32/esp32_prepare_bin.py)
endif()
esp32_init_toolchain()
# run(${T3_PORT_PATH}/setup_toolchain.sh)

#locate the python venv for the ESP32
# esp32_find_python()


endsection()
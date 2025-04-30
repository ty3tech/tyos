beginsection("RP2_INIT")


function(port_get_part_number output_var token_count sep)
    set(temp_var "")
    if (NOT DEFINED sep)
        set(sep "")
    endif()

    if (token_count GREATER 0)
        string(APPEND temp_var "${PORT_BRAND}")
    endif()
    if (token_count GREATER 1)
        string(APPEND temp_var "${sep}${PORT_NUM_CORES}")
    endif()
    if (token_count GREATER 2)
        string(APPEND temp_var "${sep}${PORT_MCU}")
    endif()
    if (token_count GREATER 3)
        string(APPEND temp_var "${sep}${PORT_RAM}")
    endif()
    if (token_count GREATER 4)
        string(APPEND temp_var "${sep}${PORT_NVM}")
    endif()
    if (token_count GREATER 5)
        string(APPEND temp_var "${sep}${PORT_NUM_GPIO}")
    endif()
    if (token_count GREATER 6)
        string(APPEND temp_var "${sep}${PORT_NUM_ANALOGUE}")
    endif()

    if (ARGN)
        string(APPEND temp_var "${sep}${ARGN}")
    endif()

    set(${output_var} ${temp_var} PARENT_SCOPE)
endfunction()

# rp2040
# rp2350
# RP 2 0 4 0
# RP - Raspberry Pi
# 2 - Number of cores
# 0 - Type of core (e.g. M0+)
# 4 - floor(log2(ram / 16k))
# 0 - floor(log2(nonvolatile / 16k))

# Product Package Internal Flash GPIO Analogue Inputs
# RP2350A QFN-60  None           30   4
# RP2350B QFN-80  None           48   8
# RP2354A QFN-60  2 MB           30   4
# RP2354B QFN-80  2 MB           48   8

macro(port_parse_part_num part_num)
    info("parsing RP2 part_num: ${part_num}")
    # TODO: error checking

    string(LENGTH ${part_num} len)
    set(i 0)

    while(${i} LESS ${len})
        string(SUBSTRING ${part_num} ${i} 1 char)
        math(EXPR i "${i} + 1" OUTPUT_FORMAT DECIMAL)

        info("got part_num char: ${char}")

        if (${i} EQUAL 1)
            # first two letters represent Raspberry Pi, can skip
            var(PORT_BRAND "rp2")
        elseif (${i} EQUAL 2)
            var(PORT_NUM_CORES ${char})
        elseif (${i} EQUAL 3)
            var(PORT_MCU ${char})
        elseif (${i} EQUAL 4)
            var(PORT_RAM ${char})
        elseif (${i} EQUAL 5)
            var(PORT_NVM ${char})
        elseif (${i} EQUAL 6)
            var(PORT_NUM_GPIO ${char})
        elseif (${i} EQUAL 7)
            var(PORT_NUM_ANALOGUE ${char})
        endif()
    endwhile()
    
    var(PORT_BRAND)
    var(PORT_MCU)
    var(PORT_RAM)
    var(PORT_NVM)
    var(PORT_NUM_GPIO)
    var(PORT_NUM_ANALOGUE)

    var(HAL_TARGET ${PORT_BRAND})

    t3_promote_common_scope_vars()
endmacro()


function(rp2_post_config_project)
    # set(PICO_DEOPTIMIZED_DEBUG 1)

    # info("including pico_sdk_init")
    # include(${PICO_SDK_PATH}/pico_sdk_init.cmake)
    # pico_sdk_init()

    # if (PICO_SDK_VERSION_STRING VERSION_LESS "2.1.0")
    #     error("Raspberry Pi Pico SDK version 2.1.0 (or later) required. Your version is ${PICO_SDK_VERSION_STRING}")
    # else()
    #     info("Raspberry Pi Pico SDK version: ${PICO_SDK_VERSION_STRING}")
    # endif()
endfunction()

# function (rp2_include_hal_caps) 
#     info("importing RP2 HAL caps files")
# endfunction()


set(CREATE_HEADERS_LIB FALSE)
set(HEADERS_TRGT_SCOPE INTERFACE)
set(HEADERS_INC_SCOPE INTERFACE)
set(HEADERS_DEF_SCOPE INTERFACE)
set(HEADERS_LINK_SCOPE INTERFACE)

set(LIB_TRGT_SCOPE STATIC)
set(LIB_LINK_SCOPE PUBLIC)
set(LIB_INC_SCOPE PUBLIC)
set(LIB_SRC_SCOPE PUBLIC)
set(LIB_DEF_SCOPE PUBLIC)

set(EXE_TRGT_SCOPE EXE)
set(EXE_LINK_SCOPE PUBLIC)
set(EXE_INC_SCOPE PUBLIC)
set(EXE_SRC_SCOPE PRIVATE)
set(EXE_DEF_SCOPE PUBLIC)

set(T3_SEPARATE_LIBS FALSE)
set(T3_STATIC_LIB FALSE)
set(T3_OUTPUT_SRC FALSE)

set(T3_ADD_EXE_BEFORE_PORT FALSE)

if (NOT DEFINED PICO_SDK_PATH)
    warn("PICO_SDK_PATH not defined, setting to ${T3_PORTS_PATH}/rp2/sdk")
    var(PICO_SDK_PATH ${T3_PORTS_PATH}/rp2/sdk)
else()
    info("PICO_SDK_PATH already set to ${PICO_SDK_PATH}")
endif()


set(PIOASM_BIN_PATH ${PICO_SDK_PATH}/tools/pioasm/build/pioasm)
t3_add_board_specs(PICO_DEBUG_MALLOC 1)

info("including pico_sdk_init")
include(${PICO_SDK_PATH}/pico_sdk_init.cmake)
pico_sdk_init()

set(PICO_DEOPTIMIZED_DEBUG 1)

if (PICO_SDK_VERSION_STRING VERSION_LESS "2.1.0")
    error("Raspberry Pi Pico SDK version 2.1.0 (or later) required. Your version is ${PICO_SDK_VERSION_STRING}")
else()
    info("Raspberry Pi Pico SDK version: ${PICO_SDK_VERSION_STRING}")
endif()

endsection()
if (NOT DEFINED ENV{STK_PATH} AND (NOT STK_PATH))
    info("STK path not defined: $ENV{STK_PATH}!")
    return()
elseif (DEFINED ENV{STK_PATH})
    set(STK_PATH $ENV{STK_PATH})
    message("Using STK_PATH from environment ('${STK_PATH}')")
else()
    message("Using STK_PATH from scope ('${STK_PATH}')")
endif ()

info("importing STK")

add_library(stk_headers)
target_include_directories(stk_headers ${STK_PATH}/include INTERFACE)

add_library(stk)
target_include_directories(stk ${STK_PATH}/src INTERFACE)
target_sources(stk INTERFACE ${src_list})
target_compile_definitions(stk INTERFACE LIB_STK=1)

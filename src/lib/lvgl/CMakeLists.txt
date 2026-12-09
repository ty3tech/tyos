beginsection("T3_LIB_LVGL")


set(LVGL_ROOT_DIR ${CMAKE_CURRENT_LIST_DIR}/lvgl)
set(TYOS_PLATFORM TRUE)
set(LVGL_LIB_PREFIX "t3_lib_")
set(LV_CONF_INCLUDE_SIMPLE OFF)
set(LV_BUILD_CONF_PATH ${CMAKE_CURRENT_LIST_DIR}/lv_conf.h CACHE STRING "" FORCE)

add_subdirectory(lvgl)

set(LVGL_TARGET ${LVGL_LIB_PREFIX}lvgl)

set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "Build demos")
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "Build examples")
set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build shared libraries")

set(T3_COMMON_DIR ${T3_SRC_PATH}/common/inc)

if (TARGET ${LVGL_TARGET})
    info("adding T3_COMMON_DIR '${T3_COMMON_DIR}' include path to LVGL target: ${LVGL_TARGET}")
    target_include_directories(${LVGL_TARGET} PUBLIC ${T3_COMMON_DIR})
else()
    error("failed to create expected LVGL target: ${LVGL_TARGET}")
endif()

# target_link_libraries(${LVGL_LIB_PREFIX}lvgl PRIVATE t3_common)
# file(GLOB_RECURSE SOURCES 
#                         ${CMAKE_CURRENT_LIST_DIR}/lv_conf.h
#                         ${LVGL_ROOT_DIR}/*.h
#                         ${LVGL_ROOT_DIR}/src/*.c
#                         ${LVGL_ROOT_DIR}/src/*.S)
# file(GLOB_RECURSE THORVG_SOURCES    
#                         ${LVGL_ROOT_DIR}/src/libs/thorvg/*.cpp
#                         ${LVGL_ROOT_DIR}/src/others/vg_lite_tvg/*.cpp)

# t3_add_defs(LV_LVGL_H_INCLUDE_SIMPLE)

# t3_create_lib(
#     LIB_PREFIX t3_lib
#     LIB_NAME lvgl
#     IMPL_SOURCES ${CMAKE_CURRENT_LIST_DIR}/lv_conf.h ${SOURCES} ${THORVG_SOURCES}
#     INC_DIRS ${CMAKE_CURRENT_LIST_DIR} ${LVGL_ROOT_DIR}/src ${LVGL_ROOT_DIR}
# )

endsection()

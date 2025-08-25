beginsection("T3_LIB_LVGL")


set(LVGL_ROOT_DIR ${CMAKE_CURRENT_LIST_DIR}/lvgl)
set(RP2_PLATFORM TRUE)
set(LVGL_LIB_PREFIX "t3_lib_")
set(LV_CONF_INCLUDE_SIMPLE OFF)
set(LV_BUILD_CONF_PATH ${CMAKE_CURRENT_LIST_DIR}/lv_conf.h CACHE STRING "" FORCE)

add_subdirectory(lvgl)

set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "Build demos")
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "Build examples")
set(BUILD_SHARED_LIBS OFF CACHE BOOL "Build shared libraries")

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

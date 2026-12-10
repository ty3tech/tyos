beginsection("T3_LIB")

t3_add_subdirectory(kissfft)
t3_add_subdirectory(pocketfft)
# t3_add_subdirectory(ht)
t3_add_subdirectory(shared)
t3_add_subdirectory(spectrum)
# t3_add_subdirectory(nuklear)
t3_add_subdirectory(mcufont)
t3_add_subdirectory(lvgl)
t3_add_subdirectory(littlefs)
# t3_add_subdirectory(binn)
# t3_add_subdirectory(hashit)
# t3_add_subdirectory(stk)

# t3_add_subdirectory(ctftbx)
# t3_add_subdirectory(stftbx)

# t3_add_subdirectory(lwip)
t3_add_subdirectory(nanoprintf)
# t3_add_subdirectory(utf8proc)


# beginsection("LIB_LVGL")

# set(LV_BUILD_CONF_PATH ${TYOS_DIR}/src/os/gui/inc/t3/gui/lvgl/lv_conf.h CACHE STRING "" FORCE)
# t3_target_compile_definitions(${T3_EXE_LIB_NAME} DEFS LV_CONF_PATH=${LV_CONF_PATH})
# t3_add_subdirectory(lvgl)
# t3_target_link_libraries(${T3_EXE_LIB_NAME} LIBS lvgl::lvgl)

# endsection()

endsection()

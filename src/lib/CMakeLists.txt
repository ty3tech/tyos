beginsection("T3_LIB")

t3_add_subdirectory(kissfft)
t3_add_subdirectory(pocketfft)
# t3_add_subdirectory(ht)
t3_add_subdirectory(shared)
t3_add_subdirectory(spectrum)
# t3_add_subdirectory(nuklear)
# t3_add_subdirectory(binn)
# t3_add_subdirectory(hashit)
# t3_add_subdirectory(stk)

# t3_add_subdirectory(ctftbx)
# t3_add_subdirectory(stftbx)

# t3_add_subdirectory(lwip)
t3_add_subdirectory(nanoprintf)
# t3_add_subdirectory(utf8proc)

# set(LV_BUILD_CONF_PATH ${TYOS_DIR}/src/os/gui/inc/t3/gui/lvgl/lvgl_config.h)
# t3_add_subdirectory(lvgl)

endsection()

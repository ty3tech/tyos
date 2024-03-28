log("creating t3_config lib")

t3_add_library(t3_config
    hal_config.c
)

# set_target_properties(t3_config PROPERTIES LINKER_LANGUAGE C)


# pack(src_list
#     ${CMAKE_CURRENT_LIST_DIR}/core.c
# )

# t3_add_impl_library(t3_avr ${src_list})


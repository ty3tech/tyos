include(${CMAKE_CURRENT_LIST_DIR}/tools/cmake/t3.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/tools/cmake/modules.cmake)

beginsection("CREATE_MODULE")

t3_configure_as_exe()

# dump_env_vars()
# dump_scope_vars()

# if (DEFINED PROJECT_SOURCE_DIR)
if (DEFINED CMAKE_CURRENT_SOURCE_DIR)
    message("CMAKE_CURRENT_SOURCE_DIR: ${CMAKE_CURRENT_SOURCE_DIR}")
    set(module_src_dir ${CMAKE_CURRENT_SOURCE_DIR})
else()
    error("CMAKE_CURRENT_SOURCE_DIR not defined, this script must be called from the project root of a module")
endif()

get_filename_component(mod_lib_name ${module_src_dir} NAME)

if (EXISTS ${module_src_dir}/src)
    info("adjusting mod_dir to use src folder: ${module_src_dir}")
    t3_include_module(MOD_NAME ${mod_lib_name} MOD_DIR ${module_src_dir}/src)
else()
    t3_include_module(MOD_NAME ${mod_lib_name} MOD_DIR ${module_src_dir})
endif()


add_subdirectory($ENV{GTRPAL_DIR} ${mod_lib_name}/build/gtrpal)


# if (DEFINED REGISTERED_MODULES_COUNT)
#     set(pre_mod_count ${REGISTERED_MODULES_COUNT})
# else()
#     set(pre_mod_count 0)
# endif()

# if (EXISTS ${module_src_dir}/src/CMakeLists.txt)
#     add_subdirectory(${module_src_dir}/src)
# endif()

# if (DEFINED REGISTERED_MODULES_COUNT)
#     set(post_mod_count ${REGISTERED_MODULES_COUNT})
# else()
#     set(post_mod_count 0)
# endif()

# if (post_mod_count GREATER pre_mod_count)
#     set(module_name ${REGISTERED_MODULES_COUNT})
#     info("module ${module_name} created using ${module_src_dir}/CMakeLists.txt found in module src dir")
# else()
#     warn("no module created using CMakeLists.txt found in module src dir, using default module template")

#     get_filename_component(mod_lib_name ${module_src_dir} NAME)

#     if (NOT DEFINED LINK_LIBS)
#         # ensure at least the core modules are linked
#         set(LINK_LIBS 
#             t3_hal
#             t3_core
#             t3_sys
#         )
#     endif()
    
#     if (EXISTS ${module_src_dir}/src)
#         set(module_src_dir ${module_src_dir}/src)
#         info("adjusting mod_dir to use src folder: ${module_src_dir}")
#     endif()
#     t3_include_module(MOD_NAME ${mod_lib_name} MOD_DIR ${module_src_dir})
#     # t3_create_module(LIB_NAME ${mod_lib_name} LIB_SRC_PATH ${module_src_dir} LINK_LIBS ${LINK_LIBS})
# endif()

endsection()
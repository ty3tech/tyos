beginsection("T3_MODULES")

t3_find_var(MODULES_ENABLED)

macro(t3_create_module)
    # extract_name_path(lib_name lib_path ${ARGN})
    # var(lib_name)
    # var(lib_path)

    # t3_create_headers_lib(plug_${lib_name})
    # t3_create_impl_lib(plug_${lib_name})

    t3_create_lib("module" ${ARGV})
    var(lib_name)
    global_add(T3_MODULES ${lib_name})

    # if (EXISTS ${lib_src_path}/config)
    #     log("adding config path module ${lib_name}")
    #     t3_add_include_paths(${lib_src_path}/config)
    # else()
    #     warn("no config dir found for module ${lib_name}")
    # endif()
endmacro()

if (DEFINED MODULES_ENABLED)
    foreach(module ${MODULES_ENABLED})
        if (EXISTS ${CMAKE_CURRENT_LIST_DIR}/${module})
            log("loading module: ${module}")
            add_subdirectory(${module})

            var(MODULE_CONFIG_FILE ${CMAKE_CURRENT_LIST_DIR}/${module}/inc/t3/modules/${module}/config.h)
            if (EXISTS ${MODULE_CONFIG_FILE})
                # TODO: multi-module support
                # t3_add_include_paths(${MODULE_CONFIG_FILE})
                set(MODULE_CONFIG_INCLUDE "t3/modules/${module}/config.h")
                log("adding MODULE_CONFIG_INCLUDE=${MODULE_CONFIG_INCLUDE}")
                t3_add_board_specs("MODULE_CONFIG_INCLUDE=\"${MODULE_CONFIG_INCLUDE}\"")
            else()
                warn("no MODULE_CONFIG_INCLUDE config.h found for module ${module}")
            endif()
        else()
            error("module dir does not exist: ${module}")
        endif()
    endforeach()
else()
    error("no modules defined")
endif()

endsection()
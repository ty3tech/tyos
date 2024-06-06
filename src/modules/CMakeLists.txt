beginsection("T3_MODULES")

t3_find_var(MODULES_ENABLED)

if (DEFINED MODULES_ENABLED)
    foreach(module ${MODULES_ENABLED})
        if (EXISTS ${CMAKE_CURRENT_LIST_DIR}/${module})
            log("loading module: ${module}")
            add_subdirectory(${module})
        else()
            error("module dir does not exist: ${module}")
        endif()
    endforeach()
else()
    error("no modules defined")
endif()

endsection()
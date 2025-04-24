beginsection("T3_ENV")


macro(t3_add_env_files)
    info("including env path: ${T3_ACTIVE_ENV_PATH}")
    t3_add_include_paths(${T3_ACTIVE_ENV_PATH})

    if (EXISTS ${T3_ACTIVE_ENV_PATH}/env.c)
        info("including env source: ${T3_ACTIVE_ENV_PATH}/env.c")

        if (${T3_SEPARATE_LIBS})
            global_add(T3_ENV_SOURCES ${T3_ACTIVE_ENV_PATH}/env.c)
        else()
            global_add(T3_COMBINED_SOURCES ${T3_ACTIVE_ENV_PATH}/env.c)
        endif()
    endif()

    if (EXISTS ${T3_ACTIVE_ENV_PATH}/env.cmake)
        info("including env cmake: ${T3_ACTIVE_ENV_PATH}/env.cmake")
        include(${T3_ACTIVE_ENV_PATH}/env.cmake)
    endif()
endmacro()

if (EXISTS ${CMAKE_CURRENT_LIST_DIR}/${GTRPAL_PRESET}/env.cmake)
    info("env folder found for active GTRPAL_PRESET ${GTRPAL_PRESET}")

    var(T3_CONFIGURE_ENV 1 PARENT)
    t3_add_defs(T3_CONFIGURE_ENV)
    set(T3_ACTIVE_ENV_PATH ${CMAKE_CURRENT_LIST_DIR}/${GTRPAL_PRESET})
    
    # info("loading env file: ${CMAKE_CURRENT_LIST_DIR}/${GTRPAL_PRESET}/env.cmake")
    # include(${CMAKE_CURRENT_LIST_DIR}/${GTRPAL_PRESET}/env.cmake)
endif()


endsection()
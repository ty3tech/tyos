
function(t3_add_os_executable target)
    if(NOT ARGN)
        error("No source files given for ${target}.")
    endif(NOT ARGN)

    beginsection("OS_EXE")

    if (NOT TARGET ${target})
        if(${T3_STATIC_LIB})
            t3_add_library(${target} FORCE SCOPE STATIC SOURCES)
            set_target_properties(${target} PROPERTIES ARCHIVE_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/${target}")
        else()
            add_executable(${target} ${T3_ENTRY_SRC})
        endif()
    endif()

    global_read(env_sources T3_ENV_SOURCES)
    if (DEFINED env_sources)
        target_sources(${target} PRIVATE ${env_sources})
    endif()


    if (${T3_SEPARATE_LIBS})
        t3_target_link_libraries(${T3_EXE_LIB_NAME}
            SCOPE ${EXE_LINK_SCOPE}
            LIBS
            t3_common
            t3_hal
            ${HAL_LIB_NAME}
            t3_core
            t3_io
            t3_sys
            t3_ic
        )
    else()
        # build combined output lib/exe
        beginsection("GTRPAL_COMBINED_LIB")
        global_read(sources T3_COMBINED_SOURCES)
        global_read(inc_dirs T3_INCLUDE_PATHS)
        global_read(env_sources T3_ENV_SOURCES)

        log("creating combined lib with sources: \n${sources}\nand include dirs: \n${inc_dirs}")
        t3_target_sources(${target} FORCE SRC_SCOPE PRIVATE SOURCES ${sources})
        t3_target_sources(${target} FORCE SRC_SCOPE PRIVATE SOURCES ${env_sources})

        if (${CREATE_HEADERS_LIB})
            t3_create_headers_lib(${target} FORCE INC_SCOPE INTERFACE INC_DIRS ${inc_dirs})
            # t3_configure_target(${OUT_HEADERS_LIB})
            # t3_target_include_directories(${OUT_HEADERS_LIB} FORCE INC_SCOPE ${HEADERS_INC_SCOPE} INC_DIRS ${inc_dirs})
            # t3_target_compile_definitions(${OUT_HEADERS_LIB} FORCE DEF_SCOPE ${HEADERS_DEF_SCOPE} DEFS ${comp_defs})
            t3_target_link_libraries(${target} FORCE LINK_SCOPE PUBLIC LIBS ${OUT_HEADERS_LIB})
        else()
            t3_target_include_directories(${target} FORCE INC_SCOPE PUBLIC INC_DIRS ${inc_dirs})
        endif()

        endsection()
        
    endif()
    
    # if (COMMAND t3_add_custom_commands)
    #     t3_add_custom_commands(${exe_file})
    # endif()

    t3_add_target(${target})

    endsection()
endfunction(t3_add_os_executable)
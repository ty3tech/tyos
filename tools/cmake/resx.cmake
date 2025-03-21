if (NOT TARGET _t3_resx)
    add_custom_target(_t3_resx)

beginsection("T3_RESX")


include(${T3_CMAKE_PATH}/__generated/resx.out.cmake)


# "INC_DEPS INC_REQS"
# ""
# "RESX"
# ""
function(t3_inc_resx)
    t3_parse_args(
        "INC_DEPS INC_REQS"
        ""
        "RESX"
        "${ARGN}"
        ""
    )

    foreach(resx ${__RESX})
        set(resx_name RESX_${resx})

        list(FIND RESX_ALL ${resx_name} resx_index)
        if (${resx_index} EQUAL -1)
            error("requested RESX: ${resx} not found in RESX_ALL")
        else()
            global_add(RESX_INC ${resx_name})
            message("RESX: RESX_${resx} has been included")
            t3_add_defs(${resx_name}=1)

            if (${__INC_DEPS})
                if (DEFINED ${resx_name}_DEPS)
                    global_add(RESX_INC ${${resx_name}_DEPS})
                    foreach (dep ${${resx_name}_DEPS})
                        t3_add_defs(${dep}=1)
                    endforeach()
                    message("RESX_DEPS: ${${resx}_DEPS} have been included")
                else()
                    error("RESX: ${resx} has no dependencies defined")
                endif()
            endif()
            if (${__INC_REQS})
                if (DEFINED ${resx_name}_REQS)
                    global_add(RESX_INC ${${resx_name}_REQS})
                    foreach (req ${${resx_name}_REQS})
                        t3_add_defs(${req}=1)
                    endforeach()
                    message("RESX_REQS: ${${resx}_REQS} have been included")
                else()
                    error("RESX: ${resx} has no requirements defined")
                endif()
            endif()
        endif()
    endforeach()
endfunction()


endsection()

endif()
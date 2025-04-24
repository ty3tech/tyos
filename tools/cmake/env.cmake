if (NOT TARGET _t3_env)
    add_custom_target(_t3_env)

include(${CMAKE_CURRENT_LIST_DIR}/utils.cmake)
    
beginsection("ENV")


macro(load_env_file env_file_path)
    if (NOT EXISTS ${env_file_path})
        warn("env file not found: ${env_file_path}")
        return()
    endif()

    info("loading env file: ${env_file}")

    file(STRINGS ${env_file_path} env_content)
    # string(REPLACE "\n" " " env_content ${env_content})
    # separate_arguments(env_content UNIX_COMMAND ${env_content})

    foreach(line ${env_content})
        string(FIND ${line} "#" i)
        if (i GREATER_EQUAL 0)
            info("skipping .env comment line: ${line}")
            continue()
        endif()
        
        string(FIND ${line} "=" i)
        if (i EQUAL -1)
            warn("skipping .env line without '=': ${line}")
            continue()
        endif()
        string(SUBSTRING ${line} 0 ${i} key)
        math(EXPR i "${i} + 1" OUTPUT_FORMAT DECIMAL)
        string(SUBSTRING ${line} ${i} -1 value)

        verbose("parsed .env line: ${key}=${value}")

        string(REGEX MATCHALL "\\$\\{([^}]*)\\}" matches ${value})

        foreach(match ${matches})
            verbose("found var match in .env line ${key}=${value}: ${match}")
            string(LENGTH ${match} match_len)
            math(EXPR match_len "${match_len} - 3" OUTPUT_FORMAT DECIMAL)
            string(SUBSTRING ${match} 2 ${match_len} word)

            verbose("found var match in .env line ${key}=${value}: ${word}")
            string(REPLACE "${match}" "${${word}}" value ${value})
        endforeach()
        
        envar(${key} ${value})
    endforeach()

    unset(i)
    unset(key)
    unset(value)
    unset(env_content)
    unset(line)
endmacro()

macro (load_env_files)
    foreach(env_loc ${ARGN})
        if (EXISTS ${env_loc})
            if (IS_DIRECTORY ${env_loc})
                verbose("loading env files from dir: ${env_loc}")
                file(GLOB env_files ${env_loc}/*.env)
                foreach(env_file ${env_files})
                    verbose("loading env file: ${env_file}")
                    load_env_file(${env_file})
                endforeach()
            else()
                verbose("found .env file: ${env_file}")
                load_env_file(${env_loc})
            endif()
        else()
            warn("env file not found: ${env_file}")
        endif()
    endforeach()
endmacro()


endsection()

endif()
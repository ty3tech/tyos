


function(parse_yaml yaml_file_path)
    file(READ ${yaml_file_path} yaml_content)
    string(REGEX REPLACE "\n" ";" yaml_content "${yaml_content}")
    foreach(line ${yaml_content})
        string(REGEX MATCH "^(.*): (.*)$" key_value ${line})
        if (NOT key_value)
            continue()
        endif()
        list(GET key_value 1 key)
        list(GET key_value 2 value)
        set(${key} ${value})
    endforeach()
endfunction()
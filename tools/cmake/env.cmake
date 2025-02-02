beginsection("ENV")

function(load_env_file env_file_path)
    file(READ ${env_file_path} env_content)
    foreach(line ${env_content})
        string(REPLACE "=" " " split)
        list(GET ${split} 0 key)
        list(GET ${split} 1 value)

        message("parsed env ${key}=${value}")
    endforeach()
endfunction()

endsection()
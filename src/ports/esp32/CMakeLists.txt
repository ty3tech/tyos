beginsection("PORTS_ESP32")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

t3_add_subdirectory(${CMAKE_CURRENT_LIST_DIR}/src)


endsection()

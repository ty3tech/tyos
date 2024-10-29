cmake_minimum_required(VERSION 3.16)



message("including ${CMAKE_CURRENT_LIST_DIR}/reqs.cmake")


include(${CMAKE_CURRENT_LIST_DIR}/reqs.cmake)


list(APPEND COMPONENT_DIRS $ENV{IDF_PATH}/components ${CMAKE_CURRENT_LIST_DIR}/components)



message("including $ENV{IDF_PATH}/tools/cmake/project.cmake")
include($ENV{IDF_PATH}/tools/cmake/project.cmake)

message("creating ESP32 project with components: ${COMPONENTS}")

# cmake_language(DEFER CALL project "${PORT_EXE_POST_BUILD}")
project(gtrpal)


# global_add(T3_LIBS __idf_t3_esp32 __idf_main)
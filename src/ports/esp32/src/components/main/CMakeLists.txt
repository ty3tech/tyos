
message("CMAKE_BINARY_DIR=${CMAKE_BINARY_DIR}")


message("including ${CMAKE_CURRENT_LIST_DIR}/../../reqs.cmake")
include(${CMAKE_CURRENT_LIST_DIR}/../../reqs.cmake)
message("CMAKE_BINARY_DIR=${CMAKE_BINARY_DIR}")


# include(ExternalProject)

# ExternalProject_Add(gtrpal
#     PREFIX gtrpal
#     SOURCE_DIR $ENV{GTRPAL_DIR}
#     # CONFIGURE_COMMAND ""
#     BUILD_ALWAYS TRUE
#     BUILD_IN_SOURCE FALSE
#     # BUILD_COMMAND make CC=${CMAKE_C_COMPILER} libquirc.a
#     # INSTALL_COMMAND ""
# )

# add_library(gtrpal STATIC IMPORTED GLOBAL)
# add_dependencies(gtrpal gtrpal_build)
# set_target_properties(gtrpal PROPERTIES IMPORTED_LOCATION ${COMPONENT_DIR}/gtrpal/libgtrpal.a)
# set_target_properties(quirc PROPERTIES INTERFACE_INCLUDE_DIRECTORIES ${COMPONENT_DIR}/gtrpal/lib)
# set_directory_properties( PROPERTIES ADDITIONAL_CLEAN_FILES "${COMPONENT_DIR}/quirc/libquirc.a")

set(GTRPAL_BUILD_DIR ${CMAKE_BINARY_DIR}/gtrpal)
message("GTRPAL_BUILD_DIR=${GTRPAL_BUILD_DIR}")

set(CMAKE_BINARY_DIR ${CMAKE_BINARY_DIR}/esp-idf)
message("CMAKE_BINARY_DIR=${CMAKE_BINARY_DIR}")

idf_component_register(
    SRC_DIRS ${CMAKE_CURRENT_LIST_DIR}
    # INCLUDE_DIRS ${CMAKE_CURRENT_LIST_DIR}/inc
    PRIV_INCLUDE_DIRS ${CMAKE_CURRENT_LIST_DIR}/inc ${GTRPAL_BUILD_DIR}/inc
    REQUIRES ${COMPONENTS}
)

message("creating ESP32 exe target ${COMPONENT_LIB}")


message("creating prebuilt lib gtrpal_os to link to EXE ${COMPONENT_LIB}")
add_prebuilt_library(gtrpal_os ${GTRPAL_BUILD_DIR}/gtrpal/libgtrpal.a)
# target_link_libraries(gtrpal_os INTERFACE gtrpal)
target_link_libraries(${COMPONENT_LIB} PRIVATE gtrpal_os)

# foreach (lib IN LISTS T3_LINK_LIBS)
#     message("linking lib ${lib} file lib${lib}.a with COMPONENT ${COMPONENT_LIB}")
#     # add_prebuilt_library(idf_${lib} "lib${lib}.a" REQUIRES idf::t3_esp32)
#     # target_link_libraries(${COMPONENT_LIB} PUBLIC idf_${lib})
#     target_link_libraries(${COMPONENT_LIB} PUBLIC ${lib})
# endforeach()


# message("linking t3 libs ${T3_LINK_LIBS} to EXE ${COMPONENT_LIB}")
# target_link_libraries(${COMPONENT_LIB} PUBLIC ${T3_LINK_LIBS})
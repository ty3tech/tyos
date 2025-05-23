

# message("importing t3.cmake")
# include($ENV{TYOS_DIR}/tools/cmake/t3.cmake)

# message("importing config_defaults.generated.cmake")
# include(${T3_CMAKE_PATH}/__generated/config_defaults.generated.cmake)

message("including ${CMAKE_CURRENT_LIST_DIR}/../../reqs.cmake")
include(${CMAKE_CURRENT_LIST_DIR}/../../reqs.cmake)
message("CMAKE_BINARY_DIR=${CMAKE_BINARY_DIR}")

# set(TYOS_OUT_DIR ${CMAKE_BINARY_DIR}/tyos)
# message("TYOS_BUILD_DIR=${TYOS_BUILD_DIR}")

# set(CMAKE_BINARY_DIR ${CMAKE_BINARY_DIR}/t3_esp32)
# message("CMAKE_BINARY_DIR=${CMAKE_BINARY_DIR}")

file(GLOB sources ${CMAKE_CURRENT_LIST_DIR} *.c)
file(GLOB sources ${CMAKE_CURRENT_LIST_DIR}/boards/ *.c)
# file(GLOB_RECURSE sources ${CMAKE_CURRENT_LIST_DIR} *.c)

# file(READ ${TYOS_OUT_DIR}/tyos.src tyos_sources)
# file(READ ${TYOS_OUT_DIR}/tyos.inc tyos_inc_dirs)
# file(READ ${TYOS_OUT_DIR}/tyos.specs tyos_specs)
# file(READ ${TYOS_OUT_DIR}/tyos.caps tyos_caps)
# file(READ ${TYOS_OUT_DIR}/tyos.defs tyos_defs)

list(APPEND sources ${tyos_sources})
message("appending T3_MAIN_FILE ${T3_MAIN_FILE} to sources")
list(APPEND sources ${T3_MAIN_FILE})
message("creating ESP32 target ${COMPONENT_LIB}")
message("  - SRCS: ${tyos_sources}")
message("  - COMPONENTS: ${COMPONENTS}")


idf_component_register(
    SRCS ${sources}
    PRIV_INCLUDE_DIRS ${CMAKE_CURRENT_LIST_DIR}/inc ${tyos_inc_dirs}
    REQUIRES ${COMPONENTS}
)

target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-error=unused-local-typedefs)
# uncomment to treat no warnings as errors:
# target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-error)


target_compile_definitions(${COMPONENT_LIB} PRIVATE ${tyos_specs})
target_compile_definitions(${COMPONENT_LIB} PRIVATE ${tyos_caps})
target_compile_definitions(${COMPONENT_LIB} PRIVATE ${tyos_defs})

message("creating ESP32 exe target ${COMPONENT_LIB}")


# message("creating prebuilt lib tyos_os to link to EXE ${COMPONENT_LIB}")
# add_prebuilt_library(tyos_os ${TYOS_BUILD_DIR}/tyos/libtyos.a)
# # target_link_libraries(tyos_os INTERFACE tyos)
# target_link_libraries(${COMPONENT_LIB} PRIVATE tyos_os)

# foreach (lib IN LISTS T3_LINK_LIBS)
#     message("linking lib ${lib} file lib${lib}.a with COMPONENT ${COMPONENT_LIB}")
#     # add_prebuilt_library(idf_${lib} "lib${lib}.a" REQUIRES idf::t3_esp32)
#     # target_link_libraries(${COMPONENT_LIB} PUBLIC idf_${lib})
#     target_link_libraries(${COMPONENT_LIB} PUBLIC ${lib})
# endforeach()


# message("linking t3 libs ${T3_LINK_LIBS} to EXE ${COMPONENT_LIB}")
# target_link_libraries(${COMPONENT_LIB} PUBLIC ${T3_LINK_LIBS})
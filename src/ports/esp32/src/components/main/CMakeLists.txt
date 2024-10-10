
include(${CMAKE_CURRENT_LIST_DIR}/../../reqs.cmake)


idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
)


# message("creating prebuilt lib gtrpal_os to link to EXE ${COMPONENT_LIB}")
# add_prebuilt_library(gtrpal_os "libgtrpal.a")
# target_link_libraries(${COMPONENT_LIB} PUBLIC gtrpal_os)


message("linking t3 libs ${T3_LINK_LIBS} to EXE ${COMPONENT_LIB}")
target_link_libraries(${COMPONENT_LIB} PUBLIC ${T3_LINK_LIBS})
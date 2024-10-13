
include(${CMAKE_CURRENT_LIST_DIR}/../../reqs.cmake)


idf_component_register(
    SRC_DIRS ${CMAKE_CURRENT_LIST_DIR}
    INCLUDE_DIRS ${CMAKE_CURRENT_LIST_DIR}/inc
    PRIV_INCLUDE_DIRS ${CMAKE_CURRENT_LIST_DIR}/inc
)


message("creating prebuilt lib gtrpal_os to link to EXE ${COMPONENT_LIB}")
# add_prebuilt_library(gtrpal_os "libgtrpal.a")
# target_link_libraries(gtrpal_os PUBLIC gtrpal)
target_link_libraries(${COMPONENT_LIB} PUBLIC gtrpal)

# foreach (lib IN LISTS T3_LINK_LIBS)
#     message("linking lib ${lib} file lib${lib}.a with COMPONENT ${COMPONENT_LIB}")
#     # add_prebuilt_library(idf_${lib} "lib${lib}.a" REQUIRES idf::t3_esp32)
#     # target_link_libraries(${COMPONENT_LIB} PUBLIC idf_${lib})
#     target_link_libraries(${COMPONENT_LIB} PUBLIC ${lib})
# endforeach()


# message("linking t3 libs ${T3_LINK_LIBS} to EXE ${COMPONENT_LIB}")
# target_link_libraries(${COMPONENT_LIB} PUBLIC ${T3_LINK_LIBS})
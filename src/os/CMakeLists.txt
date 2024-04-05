begin_section("T3_OS")

t3_gather_includes(${CMAKE_CURRENT_LIST_DIR})

# add_subdirectory(hal)
t3_create_libraries(${CMAKE_CURRENT_LIST_DIR} hal)

# t3_create_libraries(${CMAKE_CURRENT_LIST_DIR} hal)
t3_create_libraries(${CMAKE_CURRENT_LIST_DIR} core)
t3_create_libraries(${CMAKE_CURRENT_LIST_DIR} io)
t3_create_libraries(${CMAKE_CURRENT_LIST_DIR} audio)

end_section()

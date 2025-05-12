beginsection("T3_OS")


# info("adding OS include path: ${CMAKE_CURRENT_LIST_DIR}")
# t3_add_include_paths(${CMAKE_CURRENT_LIST_DIR})

# info("importing caps file: ${CMAKE_CURRENT_LIST_DIR}/caps.cmake")
# include(${CMAKE_CURRENT_LIST_DIR}/caps.cmake)

# t3_gather_includes(${CMAKE_CURRENT_LIST_DIR})


add_subdirectory(hal)
add_subdirectory(core)
add_subdirectory(io)
add_subdirectory(gui)
add_subdirectory(ic)
add_subdirectory(audio)
add_subdirectory(sys)
add_subdirectory(net)




endsection()

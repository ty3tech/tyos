log("creating t3 libraries")

add_subdirectory(core)
add_subdirectory(io)
add_subdirectory(audio)

t3_promote_common_scope_vars()

log("creating t3 libraries")

t3_add_subdirectory(core)
t3_add_subdirectory(io)
t3_add_subdirectory(audio)

t3_promote_common_scope_vars()

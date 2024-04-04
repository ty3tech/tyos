t3_target_link_libraries(t3_core
    t3_core_time
    t3_core_rand
    t3_core_log
    t3_core_core
    t3_core_hash
    t3_core_types
    t3_core_math
    t3_core_events
    t3_core_plot
)

t3_target_link_libraries(t3_core_time
    t3_core_log
    t3_core_math
    t3_core_core
)

t3_target_link_libraries(t3_core_rand
    t3_core_core
    t3_core_log
)

t3_target_link_libraries(t3_core_log
    t3_core_core
    t3_core_time
)

t3_target_link_libraries(t3_core_core
)

t3_target_link_libraries(t3_core_math
    t3_core_core
)

t3_target_link_libraries(t3_core_events
    t3_core_core
)

t3_target_link_libraries(t3_core_plot
    t3_core_math
    t3_core_log
)


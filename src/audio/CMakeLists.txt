if (NOT TARGET t3_audio_headers)
    add_library(t3_audio_headers INTERFACE)
    target_include_directories(t3_audio_headers INTERFACE ${CMAKE_CURRENT_LIST_DIR}/include)
    # link any dependent interfaces
endif()

if (NOT TARGET t3_audio)
    t3_add_impl_library(t3_audio)

    target_sources(t3_audio INTERFACE
        ${CMAKE_CURRENT_LIST_DIR}/freq_mon.c
    )

    # link any impl dependencies
endif()

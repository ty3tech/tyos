add_executable(gtr_pal
        main.c
        freq_mon.c
        )

# pull in common dependencies
target_link_libraries(gtr_pal pico_stdlib)

# create map/bin/hex/uf2 file etc.
pico_add_extra_outputs(gtr_pal)

# add url via pico_set_program_url
# example_auto_set_url(gtr_pal)

beginsection("LIB_BINN")


t3_create_lib(LIB_PREFIX t3_lib)
target_compile_definitions(t3_lib_binn INTERFACE BINN_EXTENDED)


endsection()

beginsection("LIB_BINN")


t3_create_std_lib(lib_binn)
target_compile_definitions(t3_lib_binn INTERFACE BINN_EXTENDED)


endsection()
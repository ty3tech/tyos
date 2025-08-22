beginsection("T3_LIB_MCUFONT")




t3_create_lib(
    LIB_PREFIX t3_lib
    LIB_NAME mcufont
    LIB_SRC_PATH ${CMAKE_CURRENT_LIST_DIR}/mcufont/decoder
    INC_DIRS ${CMAKE_CURRENT_LIST_DIR} ${CMAKE_CURRENT_LIST_DIR}/mcufont/decoder
)

t3_add_defs(MF_FONT_FILE_NAME="font_list.h")

endsection()

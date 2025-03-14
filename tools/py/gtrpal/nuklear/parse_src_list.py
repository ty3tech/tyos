from gtrpal.nuklear.__init__ import *

## CONTENTS OF PAQ.SH FILE:
##
##1 #!/bin/sh
##2 python3 build.py --macro NK --intro HEADER.md --pub nuklear.h --priv1 nuklear_internal.h,nuklear_math.c,nuklear_util.c,nuklear_color.c,nuklear_utf8.c,nuklear_buffer.c,nuklear_string.c,nuklear_draw.c,nuklear_vertex.c --extern stb_rect_pack.h,stb_truetype.h --priv2 nuklear_font.c,nuklear_input.c,nuklear_style.c,nuklear_context.c,nuklear_pool.c,nuklear_page_element.c,nuklear_table.c,nuklear_panel.c,nuklear_window.c,nuklear_popup.c,nuklear_contextual.c,nuklear_menu.c,nuklear_layout.c,nuklear_tree.c,nuklear_group.c,nuklear_list_view.c,nuklear_widget.c,nuklear_text.c,nuklear_image.c,nuklear_9slice.c,nuklear_button.c,nuklear_toggle.c,nuklear_selectable.c,nuklear_slider.c,nuklear_knob.c,nuklear_progress.c,nuklear_scrollbar.c,nuklear_text_editor.c,nuklear_edit.c,nuklear_property.c,nuklear_chart.c,nuklear_color_picker.c,nuklear_combo.c,nuklear_tooltip.c --outro LICENSE,CHANGELOG,CREDITS > ../nuklear.h


def parse_src_list():
    paq_file = GTRPAL_SRC_DIR["lib/nuklear/src/paq.sh"]
    src_list = paq_file.read_all()
    src_list = src_list.split(" ")
    verbose(src_list)
    i = 0
    
    for token in src_list:
        if token.startswith("--priv"):
            file_list = src_list[i + 1].split(",")
            for file in file_list:
                if file.endswith(".c"):
                    log("    ${CMAKE_CURRENT_LIST_DIR}/" + file)
        i += 1
            
    
    
if __name__ == "__main__":
    parse_src_list()
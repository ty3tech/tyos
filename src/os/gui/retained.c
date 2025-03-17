#include "t3/gui/core.h"
#include "t3/gui/retained.h"


#if OS_CAPS(GUI_CORE)
#if CFG(GUI_MODE) == GUI_MODE_RETAINED

code_t gui_interface_retained_init(gui_interface_retained_t *self) {
    self->base.impl = self;
    self->base.mode = GUI_MODE_RETAINED;
    return CODE_SUCCESS;
}

code_t gui_scene_retained_init(gui_scene_retained_t *self, gui_interface_retained_t *iface, 
    char *name, gui_color_theme_t *theme, gui_scene_handler_t on_scene_enter, gui_scene_handler_t on_scene_exit, 
    gui_scene_handler_t on_scene_update, gui_scene_handler_t on_scene_draw,
    gui_scene_handler_t on_scene_dispose) {
    gui_scene_init(&self->base, name, theme, on_scene_enter, on_scene_exit, 
        on_scene_update, on_scene_draw, on_scene_dispose);
    self->base.impl = self;
    self->is_valid = false;
    self->iface = iface;
    
    return CODE_SUCCESS;
}

#endif
#endif

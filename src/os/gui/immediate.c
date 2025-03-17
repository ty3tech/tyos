#include "t3/core.h"
#include "t3/gui/core.h"
#include "t3/gui/immediate.h"


#if OS_CAPS(GUI_CORE)
#if CFG(GUI_MODE) == GUI_MODE_IMMEDIATE


code_t gui_interface_immediate_init(gui_interface_immediate_t *self, gui_scene_immediate_fn begin_scene, 
    gui_scene_immediate_fn update_scene, gui_scene_immediate_fn draw_scene, gui_scene_immediate_fn end_scene) {
    gui_interface_init(&self->base, GUI_MODE_IMMEDIATE);
    self->base.impl = self;
    self->begin_scene = begin_scene;
    self->update_scene = update_scene;
    self->draw_scene = draw_scene;
    self->end_scene = end_scene;

    return CODE_SUCCESS;
}




code_t gui_scene_immediate_init(gui_scene_immediate_t *self, gui_interface_immediate_t *iface, 
    char *name, gui_color_theme_t *theme, gui_scene_handler_t on_scene_enter,
    gui_scene_handler_t on_scene_exit, gui_scene_handler_t on_scene_update, gui_scene_handler_t on_scene_draw,
    gui_scene_handler_t on_scene_dispose) {
    gui_scene_init(&self->base, name, theme, on_scene_enter, on_scene_exit, 
        on_scene_update, on_scene_draw, on_scene_dispose);
    self->iface = iface;
    self->base.impl = self;
    return CODE_SUCCESS;
}

#endif
#endif

#include "t3/core.h"
#include "t3/gui/core.h"
#include "t3/gui/immediate.h"


#if OS_CAPS(GUI_CORE)
#if CFG(GUI_MODE) == GUI_MODE_IMMEDIATE


code_t gui_interface_immediate_init(gui_interface_immediate_t *self, gui_scene_immediate_fn begin_scene, 
    gui_scene_immediate_fn update_scene, gui_scene_immediate_fn draw_scene, gui_scene_immediate_fn end_scene) {
    gui_interface_init(&self->base, GUI_MODE_IMMEDIATE);
    self->base.impl = self;
    // TODO: none of these handlers are used in the current implementation,
    self->begin_scene = begin_scene;
    self->update_scene = update_scene;
    self->draw_scene = draw_scene;
    self->end_scene = end_scene;

    return CODE_SUCCESS;
}

code_t gui_scene_immediate_init(gui_scene_immediate_t *self, gui_interface_immediate_t *iface, 
    char *name, gui_scene_config_t *config) {
    if (config != NULL && config->impl == NULL) {
        config->impl = self;
    }
    gui_scene_init(&self->base, name, config);
    self->iface = iface;
    if (self->base.impl == NULL) {
        self->base.impl = self;
    }
    return CODE_SUCCESS;
}

#endif
#endif

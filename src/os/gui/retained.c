#include "t3/gui/core.h"
#include "t3/gui/retained.h"


#if OS_CAPS(GUI_CORE)
#if CFG(GUI_MODE) == GUI_MODE_RETAINED

code_t gui_interface_retained_init(gui_interface_retained_t *self, gui_impl_t impl_type) {
    self->base.impl = self;
    self->base.mode = GUI_MODE_RETAINED;
    self->base.impl_type = impl_type;
    return CODE_SUCCESS;
}

code_t gui_scene_retained_init(gui_scene_retained_t *self, gui_interface_retained_t *iface, 
    char *name, gui_scene_config_t *config) {
    gui_scene_init(&self->base, name, config);
    self->impl = NULL;
    self->base.impl = self;
    self->is_valid = false;
    self->iface = iface;
    
    return CODE_SUCCESS;
}

#endif
#endif

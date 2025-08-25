#pragma once


#include "t3/core.h"
#include "t3/gui/core.h"
#include "t3/gui/theme.h"



#if OS_CAPS(GUI_CORE)
#if CFG(GUI_MODE) == GUI_MODE_RETAINED

typedef struct __gui_scene_retained gui_scene_retained_t;

typedef code_t (*gui_scene_retained_fn)(gui_scene_retained_t *scene);

typedef struct {
    gui_interface_t base;
    impl_t impl;
} gui_interface_retained_t;

//======== GUI_SCENE ========//
typedef struct __gui_scene_retained {
    gui_scene_t base;
    gui_interface_retained_t *iface;
    bool is_valid;
    impl_t impl;
} gui_scene_retained_t;


code_t gui_interface_retained_init(gui_interface_retained_t *self, gui_impl_t impl_type);

code_t gui_scene_retained_init(gui_scene_retained_t *self, gui_interface_retained_t *iface, 
    char *name, gui_scene_config_t *config);


#endif
#endif

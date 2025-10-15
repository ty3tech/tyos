#include "t3/gui/tyui/tyui.h"


#if OS_CAPS(GUI_TYUI)

static code_t __on_scene_enter(gui_scene_t *scene) {
    validate(scene != NULL);
    validate(scene->engine != NULL);
    validatec(scene->gui_type == GUI_IMPL_TYUI, CODE_INVALID_ARGS);
    
    tyui_scene_t *self = (tyui_scene_t *)scene;

    if (self->on_scene_enter != NULL) {
        return self->on_scene_enter(self);
    }

    return CODE_UNHANDLED;
}

#if OS_CAPS(GUI_INPUT)
static gui_input_handler_result_t __on_scene_handle_input(gui_scene_t *scene, gui_input_mgr_t *input_mgr) {
    validate(scene != NULL);
    validate(scene->engine != NULL);
    validatec(scene->gui_type == GUI_IMPL_TYUI, CODE_INVALID_ARGS);

    tyui_scene_t *self = (tyui_scene_t *)scene;

    if (self->on_scene_handle_input != NULL) {
        return self->on_scene_handle_input(self, input_mgr);
    }

    return GUI_INPUT_HANDLER_RESULT_UNHANDLED;
}
#endif

static code_t __on_scene_update(gui_scene_t *scene) {
    validate(scene != NULL);
    validate(scene->engine != NULL);
    validatec(scene->gui_type == GUI_IMPL_TYUI, CODE_INVALID_ARGS);

    tyui_scene_t *self = (tyui_scene_t *)scene;

    if (self->on_scene_update != NULL) {
        return self->on_scene_update(self);
    }

    return CODE_UNHANDLED;
}

static code_t __on_scene_draw(gui_scene_t *scene) {
    validate(scene != NULL);
    validate(scene->engine != NULL);
    validatec(scene->gui_type == GUI_IMPL_TYUI, CODE_INVALID_ARGS);

    tyui_scene_t *self = (tyui_scene_t *)scene;

    if (self->on_scene_draw != NULL) {
        return self->on_scene_draw(self);
    }

    return CODE_UNHANDLED;
}

static code_t __on_scene_exit(gui_scene_t *scene) {
    validate(scene != NULL);
    validate(scene->engine != NULL);
    validatec(scene->gui_type == GUI_IMPL_TYUI, CODE_INVALID_ARGS);

    tyui_scene_t *self = (tyui_scene_t *)scene;

    if (self->on_scene_exit != NULL) {
        return self->on_scene_exit(self);
    }

    return CODE_UNHANDLED;
}

static code_t __on_scene_dispose(gui_scene_t *scene) {
    validate(scene != NULL);
    validate(scene->engine != NULL);
    validatec(scene->gui_type == GUI_IMPL_TYUI, CODE_INVALID_ARGS);

    tyui_scene_t *self = (tyui_scene_t *)scene;

    if (self->on_scene_dispose != NULL) {
        return self->on_scene_dispose(self);
    }

    return CODE_UNHANDLED;
}

code_t tyui_init(tyui_interface_t *iface, canvas_t *canvas) {
    validate(iface != NULL);
    validate(canvas != NULL);

    iface->base.base.impl = iface;
    iface->base.base.impl_type = GUI_IMPL_TYUI;
    iface->base.base.mode = GUI_MODE_IMMEDIATE;
    // TODO: none of these handlers are used in the current implementation,
    iface->base.begin_scene = NULL;
    iface->base.update_scene = NULL;
    iface->base.draw_scene = NULL;
    iface->base.end_scene = NULL;

    return CODE_SUCCESS;
}

code_t tyui_scene_init(tyui_scene_t *self, tyui_interface_t *iface, char *name, 
    tyui_scene_config_t *config) {
    validate(self != NULL);
    validate(iface != NULL);
    validate(name != NULL);

    if (config == NULL) {
        config = &TYUI_SCENE_CONFIG();
    }

    self->iface = iface;
    self->base.base.name = name;

    self->on_scene_dispose = config->on_scene_dispose;
    self->on_scene_enter = config->on_scene_enter;
    self->on_scene_exit = config->on_scene_exit;
    self->on_scene_update = config->on_scene_update;
    self->on_scene_draw = config->on_scene_draw;
# if OS_CAPS(GUI_INPUT)
    self->on_scene_handle_input = config->on_scene_handle_input;
#endif
    gui_scene_config_t base_config = GUI_SCENE_CONFIG();
    base_config.gui_type = GUI_IMPL_TYUI;
    if (config->theme != NULL) {
        base_config.theme = &config->theme->base;
    }
    base_config.on_scene_enter = __on_scene_enter;
    base_config.on_scene_exit = __on_scene_exit;
    base_config.on_scene_dispose = __on_scene_dispose;
    base_config.on_scene_update = __on_scene_update;
    base_config.on_scene_draw = __on_scene_draw;
# if OS_CAPS(GUI_INPUT)
    base_config.on_scene_handle_input = __on_scene_handle_input;
#endif

    return gui_scene_immediate_init(&self->base, &iface->base, name, &base_config);
}

#endif


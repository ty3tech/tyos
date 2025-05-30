#include "t3/gui/menu.h"
#include "t3/core/log.h"




static code_t __load_menu_item(menu_t *self, menu_item_t *menu_item) {
    if (menu_item != NULL) {
        menu_state_t *menu_state = &self->state;
        menu_item->parent = menu_state->active_menu;
        menu_state->active_menu = menu_item;
        menu_state->menu_scroll = 0;

        if (menu_item->child_count > 0) {
            menu_state->selected_index = 0;
            menu_state->selected_menu = menu_item->children[0];
        } else {
            menu_state->selected_index = INDEX_INVALID;
            menu_state->selected_menu = NULL;
        }
    } else {
        self->state.active_menu = NULL;
        self->state.selected_index = INDEX_INVALID;
        self->state.selected_menu = NULL;
        self->state.menu_scroll = 0;
    }

#if OS_CAPS(CORE_EVENTS)
    event_emit(&self->on_load_menu_item, self, menu_item);
#else
    if (menu_state->menu->load_menu_item == NULL) {
        return error(CODE_INVALID_STATE, "menu_state.load_menu is NULL");
    } else {
        menu_state->menu->on_load_menu_item(menu);
    }
#endif
    
    return CODE_SUCCESS;
}

static void __select_menu_item(menu_t *self, int index) {
    int offset = self->state.selected_index - self->state.menu_scroll;

    self->state.selected_index = index;
    offset = self->state.selected_index - self->state.menu_scroll;
    self->state.menu_scroll += offset;
    
#if OS_CAPS(CORE_EVENTS)
    menu_item_t *menu_item;
    if (self->state.active_menu == NULL) {
        menu_item = arraylist_get(&self->root_items, index);
    } else {
        menu_item = self->state.active_menu->children[index];    
    }

    if (menu_item == NULL) {
        error(CODE_INVALID_SELECTION, "menu_item is NULL");
        return;
    }

    self->state.selected_menu = menu_item;

    if (menu_item->index != index) {
        error(CODE_INVALID_SELECTION, "menu_item index: %d does not match selected index: %d", menu_item->index, index);
    }

    event_emit(&self->on_select_menu_item, self, menu_item);
#else
    if (self->on_select_menu_item != NULL) {
        self->on_select_menu_item(self, index);
    }
#endif
}


void menu_init(menu_t *self, menu_config_t *config) {
    if (config == NULL) {
        config = &MENU_CONFIG();
    }
    self->impl = config->impl;

#if OS_CAPS(CORE_EVENTS)
    event_init(&self->on_load_menu_item);
    event_init(&self->on_navigate);
    event_init(&self->on_select_menu_item);
    event_init(&self->on_show_request);

    if (config->on_load_menu_item != NULL) {
        event_subscribe(&self->on_load_menu_item, config->on_load_menu_item, self);
    }
    if (config->on_navigate != NULL) {
        event_subscribe(&self->on_navigate, config->on_navigate, self);
    }
    if (config->on_select_menu_item != NULL) {
        event_subscribe(&self->on_select_menu_item, config->on_select_menu_item, self);
    }
    if (config->on_show_request != NULL) {
        event_subscribe(&self->on_show_request, config->on_show_request, self);
    }
#else
    self->on_load_menu_item = config->on_load_menu_item;
    self->on_navigate = config->on_navigate;
    self->on_select_menu_item = config->on_select_menu_item;
    self->on_show_request = config->on_show_request;
#endif

    arraylist_config_t arr_cfg = ARRAYLIST_CONFIG();
    arr_cfg.item_type.datatype = DATATYPE_PTR;
    arr_cfg.item_type.size_hint = sizeof(menu_item_t*);
    arr_cfg.init_capacity = config->root_item_count;
    arr_cfg.item_init.prealloc = false;
    arraylist_init(&self->root_items, &arr_cfg);

    if (config->root_items != NULL) {
        if (config->root_item_count == 0) {
            error(CODE_INVALID_SIZE, "menu_init: root_items is not NULL but root_item_count is 0");
        } else {
            for (int i = 0; i < config->root_item_count; i++) {
                menu_item_t *item = config->root_items[i];
                if (item == NULL) {
                    continue;
                }
                item->parent = NULL;
                item->index = i;
                item->menu = self;
                arraylist_add(&self->root_items, item);
            }
        }
    }
    
    menu_state_init(&self->state, self);
}

menu_item_t *menu_nav_back(menu_t *self) {
    if (self->state.active_menu != NULL && self->state.active_menu->parent != NULL) {
        __load_menu_item(self, self->state.active_menu->parent);
    } else if (self->state.active_menu != NULL) {
        __load_menu_item(self, NULL);
    }
    return self->state.active_menu;
}

void *menu_navigate(menu_t *self, int8_t dir) {
    if (self->state.is_menu_active) {
#if OS_CAPS(CORE_EVENTS)
        // TODO: need events to be able to pass results back
        event_emit(&self->on_navigate, self, &dir);
#else
        if (self->on_navigate != NULL && self->on_navigate(self, dir)) {
            return NULL;
        }
#endif
        
        int new_index = self->state.selected_index;

        new_index += dir;
        if (new_index < 0) {
            new_index = 0;
        } else {
            if (self->state.active_menu != NULL) {
                if (new_index >= self->state.active_menu->child_count) {
                    new_index = self->state.active_menu->child_count - 1;
                }
            } else {
                if (new_index >= self->root_items.count) {
                    new_index = self->root_items.count - 1;
                }
            }
        }

        if (new_index != self->state.selected_index) {
            __select_menu_item(self, new_index);
        }
    } else {
#if OS_CAPS(CORE_EVENTS)
        event_emit(&self->on_show_request, self, &dir);
#else
        if (self->on_show_request != NULL) {
            self->on_show_request(self, dir);
        }
#endif
    }

    return NULL;
}






void menu_state_init(menu_state_t *self, menu_t *menu) {
    self->menu = menu;
    self->active_menu = NULL;
    self->is_menu_active = false;
    self->selected_menu = NULL;
    self->selected_index = -1;
    self->menu_scroll = 0;
}




menu_item_t *menu_item_create(char *title, menu_item_config_t *config) {
    menu_item_t *self = MALLOC(sizeof(menu_item_t));
    if (self == NULL) {
        error(CODE_ALLOC_FAIL, "failed to alloc for menu_item_t");
        return NULL;
    }
    menu_item_init(self, title, config);
    return self;
}

void menu_item_init(menu_item_t *self, char *title, menu_item_config_t *config) {
    if (config == NULL) {
        config = &MENU_ITEM_CONFIG();
    }
    self->title = title;
    self->description = config->description;
    self->action = config->action;
    self->selected_child_index = INDEX_INVALID;
    self->parent = NULL;
    self->index = -1;
    self->children = NULL;
    self->child_count = 0;
    self->impl = config->impl;
    self->menu = NULL;
}

menu_item_t *menu_item_create_child(menu_item_t *self, char *title, menu_item_config_t *config) {
    menu_item_t *child = menu_item_create(title, config);
    if (child == NULL) {
        error(CODE_ALLOC_FAIL, "failed to alloc for menu_item_t");
        return NULL;
    }
    menu_item_add_child(self, child);
    return child;
}

code_t menu_item_init_child(menu_item_t *self, menu_item_t *child, char *title, menu_item_config_t *config) {
    menu_item_init(child, title, config);
    return menu_item_add_child(self, child);
}

code_t menu_item_add_child(menu_item_t *self, menu_item_t *child) {
    void *children = REALLOC(self->children, sizeof(menu_item_t *) * (self->child_count + 1));
    if (children == NULL) {
        return error(CODE_ALLOC_FAIL, "failed to alloc for menu_item_t");
    }
    self->children = children;
    child->parent = self;
    child->menu = self->menu;
    child->index = self->child_count;
    self->children[self->child_count++] = child;
    return CODE_SUCCESS;
}

code_t menu_item_insert_child(menu_item_t *self, menu_item_t *child, int index) {
    void *children = mem->realloc(self->children, sizeof(menu_item_t) * (self->child_count + 1));
    if (children == NULL) {
        return error(CODE_ALLOC_FAIL, "failed to alloc for menu_item_t");
    }
    self->children = children;
    child->index = index;
    child->parent = self;
    child->menu = self->menu;

    for (int i = self->child_count; i >= index; i--) {
        self->children[i]->index++;
        self->children[i + 1] = self->children[i];
    }

    self->children[child->index] = child;
    self->child_count++;

    return CODE_SUCCESS;
}

menu_item_t *menu_item_remove_child_at(menu_item_t *self, int index) {
    // TODO: implement
    return NULL;
}

code_t menu_item_remove_child(menu_item_t *self, menu_item_t *child) {
    for (int i = child->index; i < self->child_count - 1; i++) {
        self->children[i] = self->children[i + 1];
        self->children[i]->index--;
    }

    self->child_count--;

    child->index = -1;
    child->parent = NULL;
    child->menu = NULL;

    void *children = mem->realloc(self->children, sizeof(menu_item_t) * (self->child_count - 1));
    if (children == NULL) {
        return error(CODE_ALLOC_FAIL, "failed to alloc for menu_item_t");
    }
    self->children = children;

    return CODE_SUCCESS;
}

code_t menu_item_activate(menu_item_t *self) {
    validatec(self != NULL, CODE_NULL_REF);
    
    if (self->action != NULL) {
        // TODO: we are not setting this as the active menu item because we don't know what the
        // action handler does, it may change the menu item or just invoke some other function
        // so it is up to the action handler to set the active menu item which 
        // is not necessarily intuitive after calling 'menu_item_activate'...
        // maybe the action handler should return in indication of whether it is now active or something?
        code_t result = self->action(self);

        if (self->menu->state.active_menu == self) {
            __load_menu_item(self->menu, self);
        }

        return result;
    } else if (self->children != NULL) {
        return __load_menu_item(self->menu, self);
    } else {
        return error(CODE_INVALID_ACTION, "Menu item '%s' has no action or children", self->title);
    }
}

code_t menu_item_is_active(menu_item_t *self) {
    return self->menu != NULL && self->menu->state.active_menu == self;
}

// if the menu item it is selected, it is not active but is highlighted/hovered/etc. and
// will be activated when the user presses the select button
code_t menu_item_is_selected(menu_item_t *self) {
    return self->menu != NULL && self->menu->state.selected_menu == self;
}
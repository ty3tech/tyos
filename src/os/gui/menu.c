#include "t3/gui/menu.h"
#include "t3/core/log.h"
#include "t3/math.h"




static code_t __load_menu_item(menu_t *self, menu_item_t *menu_item) {
    if (menu_item != NULL) {
        menu_state_t *menu_state = &self->state;

        // if (menu_item->parent != self->state.active_menu) {
        //     return error(CODE_INVALID_STATE, "menu_item.parent does not match menu_state.active_menu");
        // }

        // menu_item->parent = menu_state->active_menu;
        menu_state->active_menu = menu_item;
        menu_state->menu_scroll = 0;

        if (menu_item->child_count > 0) {
            if (menu_item->selected_child_index >= 0 && menu_item->selected_child_index < menu_item->child_count) {
                menu_state->selected_menu = menu_item->children[menu_item->selected_child_index];
            } else {
                menu_item->selected_child_index = 0;
                menu_state->selected_menu = menu_item->children[0];
            }
        } else {
            menu_item->selected_child_index = INDEX_INVALID;
            menu_state->selected_menu = NULL;
        }
    } else {
        self->state.active_menu = NULL;
        if (self->root_items.count > 0) {
            if (self->state.selected_index >= 0 && self->state.selected_index < self->root_items.count) {
                self->state.selected_menu = arraylist_get(&self->root_items, self->state.selected_index);
            } else {
                self->state.selected_index = 0;
                self->state.selected_menu = arraylist_get(&self->root_items, 0);
            }
        } else {
            self->state.selected_index = INDEX_INVALID;
            self->state.selected_menu = NULL;
        }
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

static code_t __select_menu_item(menu_t *self, sindex_t index) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(index >= 0, CODE_OUT_OF_BOUNDS);
    
    sindex_t prev_index;
    if (self->state.active_menu == NULL) {
        validatec(index < self->root_items.count, CODE_OUT_OF_BOUNDS);
        prev_index = self->state.selected_index;
        self->state.selected_index = index;
    } else {
        validatec(index < self->state.active_menu->child_count, CODE_OUT_OF_BOUNDS);
        prev_index = self->state.active_menu->selected_child_index;
        self->state.active_menu->selected_child_index = index;
    }
    
    int offset = prev_index - self->state.menu_scroll;
    self->state.menu_scroll += offset;
    
#if OS_CAPS(CORE_EVENTS)
    menu_item_t *menu_item;
    if (self->state.active_menu == NULL) {
        menu_item = arraylist_get(&self->root_items, index);
    } else {
        menu_item = self->state.active_menu->children[index];    
    }

    if (menu_item == NULL) {
        return error(CODE_INVALID_SELECTION, "menu_item is NULL");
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

    return CODE_SUCCESS;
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
    event_init(&self->on_hide_request);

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
    if (config->on_hide_request != NULL) {
        event_subscribe(&self->on_hide_request, config->on_hide_request, self);
    }
#else
    self->on_load_menu_item = config->on_load_menu_item;
    self->on_navigate = config->on_navigate;
    self->on_select_menu_item = config->on_select_menu_item;
    self->on_show_request = config->on_show_request;
    self->on_hide_request = config->on_hide_request;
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

code_t menu_add_item(menu_t *self, menu_item_t *item) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(item != NULL, CODE_NULL_REF);

    if (arraylist_contains(&self->root_items, item)) {
        return error(CODE_INVALID_STATE, "menu_item already exists in menu");
    }

    if (item->menu != NULL && item->menu != self) {
        warn("menu_item %s already has a menu assigned, reassigning to new menu", item->title);
        try(menu_remove_item(item->menu, item));
    }

    item->menu = self;
    item->index = self->root_items.count;

    if (item->parent != NULL) {
        warn("menu_add_item: unparenting menu_item %s from %s", item->title, item->parent->title);
        menu_item_remove_child(item, item->parent);
        item->parent = NULL;
    }

    return arraylist_add(&self->root_items, item);
}

code_t menu_remove_item(menu_t *self, menu_item_t *item) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(item != NULL, CODE_NULL_REF);

    if (item->menu != self) {
        return error(CODE_INVALID_STATE, "menu_item does not belong to this menu");
    }

    item->menu = NULL;
    item->index = -1;
    item->parent = NULL;

    if (arraylist_remove(&self->root_items, item) == CODE_SUCCESS) {
        return CODE_SUCCESS;
    } else {
        return error(CODE_NOT_FOUND, "failed to remove menu item '%s' from menu", item->title);
    }
}

code_t menu_show(menu_t *self) {
    if (!self->state.is_menu_active) {
        self->state.is_menu_active = true;
#if OS_CAPS(CORE_EVENTS)
        event_emit(&self->on_show_request, self, NULL);
#else
        if (self->on_show_request != NULL) {
            self->on_show_request(self);
        }
#endif
        return CODE_SUCCESS;
    } else {
        return CODE_NO_CHANGE;
    }
}

code_t menu_hide(menu_t *self) {
    validatec(self != NULL, CODE_NULL_REF);
    if (self->state.is_menu_active) {
        self->state.is_menu_active = false;
#if OS_CAPS(CORE_EVENTS)
        event_emit(&self->on_hide_request, self, NULL);
#else
        if (self->on_hide_request != NULL) {
            self->on_hide_request(self);
        }
#endif
        return CODE_SUCCESS;
    } else {
        return CODE_NO_CHANGE;
    }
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
        sindex_t new_index;
        if (self->state.active_menu == NULL) {
            new_index = clamp32(self->state.selected_index + dir, 0, self->root_items.count - 1);
            if (new_index != self->state.selected_index) {
                // self->state.selected_index = new_index;
                __select_menu_item(self, new_index);
            }
        } else {
            new_index = clamp32(self->state.active_menu->selected_child_index + dir, 0, self->state.active_menu->child_count - 1);
            if (new_index != self->state.active_menu->selected_child_index) {
                // self->state.active_menu->selected_child_index = new_index;
                __select_menu_item(self, new_index);
            }
        }
    } else {
        menu_show(self);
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
    if_not_try(menu_item_init(self, title, config)) {
        FREE(self);
        error(_os_code, "failed to init menu_item_t '%s'", title);
    }
    return self;
}

code_t menu_item_init(menu_item_t *self, char *title, menu_item_config_t *config) {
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
    self->icon = config->icon;
    self->flags = config->flags;

    if (config->parent != NULL) {
        try_fail(menu_item_add_child(config->parent, self));
        if (self->parent != config->parent) {
             // The parent should have been set by menu_item_add_child
            return error(CODE_ALLOC_FAIL, "failed to add menu item '%s' to parent '%s'", title, config->parent->title);
        }
    } else if (config->menu != NULL) {
        try_fail(menu_add_item(config->menu, self));
        if (self->menu != config->menu) {
            return error(CODE_INVALID_STATE, "menu_item '%s' was not added to the menu '%p'", title, config->menu);
        }
    }

    if (config->children != NULL) {
        for (slen_t i = 0; i < config->child_count; i++) {
            menu_item_t *child = config->children[i];
            if (menu_item_add_child(self, child) != CODE_SUCCESS) {
                return error(CODE_ALLOC_FAIL, "failed to add child menu item '%s' to parent '%s'", child->title, title);
            }
        }
    }

    return CODE_SUCCESS;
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

bool menu_item_is_active(menu_item_t *self) {
    return self->menu != NULL && self->menu->state.active_menu == self;
}

// if the menu item it is selected, it is not active but is highlighted/hovered/etc. and
// will be activated when the user presses the select button
bool menu_item_is_selected(menu_item_t *self) {
    if (self->parent == NULL) {
        // if the parent is NULL, it is a root item
        return self->menu != NULL && self->menu->state.selected_index == self->index && 
            self->menu->state.selected_menu == self;
    } else {
        // if the parent is not NULL, it is a child item
        if (self->parent->selected_child_index < 0 || self->parent->selected_child_index >= self->parent->child_count) {
            return false; // invalid selection
        }
        return self->menu != NULL && self->menu->state.selected_menu == self && 
            self->parent->children[self->parent->selected_child_index] == self;
    }
    return self->menu != NULL && self->menu->state.selected_menu == self;
}
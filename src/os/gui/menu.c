#include "t3/gui/menu.h"
#include "t3/core/log.h"


menu_item_t *menu_item_create(char *title, menu_action_t action) {
    menu_item_t *self = mem->alloc(sizeof(menu_item_t));
    menu_item_init(self, title, action);
    return self;
}

void menu_item_init(menu_item_t *self, char *title, menu_action_t action) {
    self->title = title;
    self->action = action;
    self->parent = NULL;
    self->index = -1;
    self->children = NULL;
    self->child_count = 0;
    self->impl = NULL;
}

menu_item_t *menu_item_create_child_at(menu_item_t *self, int index, char *title, menu_action_t action) {
    // TODO: implement
    return NULL;
}

menu_item_t *menu_item_create_child(menu_item_t *self, char *title, menu_action_t action) {
    menu_item_t *child = mem->alloc(sizeof(menu_item_t));
    if (child == NULL) {
        error(CODE_ALLOC_FAIL, "failed to alloc for menu_item_t");
        return NULL;
    }
    menu_item_init(child, title, action);
    menu_item_add_child(self, child);
    return child;
}

code_t menu_item_add_child(menu_item_t *self, menu_item_t *child) {
    void *children = mem->realloc(self->children, sizeof(menu_item_t) * (self->child_count + 1));
    if (children == NULL) {
        return error(CODE_ALLOC_FAIL, "failed to alloc for menu_item_t");
    }
    self->children = children;
    child->parent = self;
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

    void *children = mem->realloc(self->children, sizeof(menu_item_t) * (self->child_count - 1));
    if (children == NULL) {
        return error(CODE_ALLOC_FAIL, "failed to alloc for menu_item_t");
    }
    self->children = children;

    return CODE_SUCCESS;
}

static code_t __load_menu(menu_item_t *menu, menu_state_t *menu_state) {
    menu->parent = menu_state->active_menu;

    if (menu_state->load_menu != NULL) {
        menu_state->active_menu = menu;
        menu_state->selected_index = 0;
        menu_state->menu_scroll = 0;
        
        menu_state->load_menu(menu);
    } else {
        return error(CODE_INVALID_STATE, "menu_state.load_menu is NULL");
    }

    return CODE_SUCCESS;
}

code_t menu_item_invoke(menu_item_t *self, menu_state_t *menu_state) {
    if (self->action != NULL) {
        self->action(self);
    } else if (self->children != NULL) {
        __load_menu(self, menu_state);
    } else {
        return error(CODE_INVALID_ACTION, "Menu item '%s' has no action or children", self->title);
    }
    return CODE_SUCCESS;
}

void menu_state_init(menu_state_t *self, menu_item_t *root, menu_action_t load_menu) {
    self->root = root;
    self->active_menu = root;
    self->selected_index = 0;
    self->menu_scroll = 0;
    self->load_menu = load_menu;
}

menu_item_t *menu_nav_back(menu_state_t *state) {
    state->on_rotate = NULL;
    if (state->active_menu->parent != NULL) {
        __load_menu(state->active_menu->parent, state);
    } else {
        __load_menu(state->root, state);
    }
    return state->active_menu;
}
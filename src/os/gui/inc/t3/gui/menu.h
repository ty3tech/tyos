#pragma once

#include "t3/core.h"

struct __menu_item;

typedef void(*menu_action_t)(struct __menu_item *self);


typedef struct __menu_item {
    char *title;
    char *description;
    int index;
    struct __menu_item *parent;
    struct __menu_item **children;
    slen_t child_count;
    menu_action_t action;
    void *impl;
} menu_item_t;

typedef struct {
    menu_item_t *root;
    bool menu_active;
    menu_item_t *active_menu;
    int selected_index;
    int menu_scroll;
    void(*load_menu)(menu_item_t *menu);
    bool(*on_rotate)(int delta);
} menu_state_t;

// typedef struct {
//     arraylist_t *root_items;
//     menu_item_t *active_menu;
//     int selected_index;
// } menu_t;


void menu_state_init(menu_state_t *self, menu_item_t *root, menu_action_t load_menu);
menu_item_t *menu_nav_back(menu_state_t *menu_state);


menu_item_t *menu_item_create(char *title, menu_action_t action);
void menu_item_init(menu_item_t *self, char *title, menu_action_t action);
menu_item_t *menu_item_create_child(menu_item_t *self, char *title, menu_action_t action);
code_t menu_item_add_child(menu_item_t *self, menu_item_t *child);
code_t menu_item_insert_child(menu_item_t *self, menu_item_t *child, int index);
code_t menu_item_remove_child(menu_item_t *self, menu_item_t *child);
code_t menu_item_invoke(menu_item_t *self, menu_state_t *menu_state);

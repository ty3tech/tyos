#include "t3/modules/tests/unit_test/module.h"


#define TEST_OBJ_COUNT 100
#define TEST_RUN_COUNT 20
#define TOTAL_TEST_COUNT (TEST_OBJ_COUNT * TEST_RUN_COUNT)

typedef enum {
    LINKLIST_TEST_ACTION_PUSH,
    LINKLIST_TEST_ACTION_ENQUEUE,
    LINKLIST_TEST_ACTION_POP,
    LINKLIST_TEST_ACTION_DEQUEUE,
    LINKLIST_TEST_ACTION_INSERT_BEFORE,
    LINKLIST_TEST_ACTION_INSERT_AFTER,
} linklist_test_action_t;

typedef struct {
    debug_name();
    int id;
    int int1;
    int int2;
    bytes_t *blob;
    bool is_in_list;
} linklist_test_obj_t;

static linklist_test_obj_t *__test_objs[TEST_RUN_COUNT];
static char __log_buffer[512];
static blob_t __log_blob;
static stream_t __log_stream;
static component_log_t __log;

void unit_test_linklist_run(cr_t *cr) {

}

code_t __test_error(unit_test_t *test, code_t code, char *msg, ...) {
    test->failed++;
    if (msg != NULL) {
        va_list valist;
        va_start(valist, msg);
        component_errorv(&__log, code, msg, valist);
        va_end(valist);
    }
    return code;
}

void __test_begin(unit_test_t *test, char *msg, ...) {
    test->total++;
    if (msg != NULL) {
        va_list valist;
        va_start(valist, msg);
        component_infov(&__log, msg, valist);
        va_end(valist);
    }
}

void __test_pass(unit_test_t *test, char *msg, ...) {
    test->passed++;
    if (msg != NULL) {
        va_list valist;
        va_start(valist, msg);
        component_infov(&__log, msg, valist);
        va_end(valist);
    }
}

void *linklist_get_random_item(linklist_t *list) {
    if (list->count == 0) {
        return NULL;
    }

    linklist_test_obj_t *item = NULL;
    int attempts = 0;

    do {
        index_t index = rand_range32(0, list->count - 1);
        item = linklist_get_at(list, index);
        attempts++;
    } while (attempts < 100 && item == NULL);

    return item;
}

static char __log_tag_buf[32];

static char *__get_log_tag(void *source) {
    unit_test_t *test = (unit_test_t *)source;
    if (test == NULL) {
        return "linklist_test";
    }
    snprintf(__log_tag_buf, sizeof(__log_tag_buf), "(%d/%d)", test->total, TOTAL_TEST_COUNT);
    return __log_tag_buf;
}

unit_test_t *run_test_linklist(cr_t *cr) {
    int i = 0;
    cr_context(unit_test_t, test);

    len_t mem_start = mem->stats->total.available;
    cr_begin();

    log_config_t log_config = LOG_CONFIG();
    log_config.get_tag = __get_log_tag;
    component_log_init(&__log, test, "linklist_test", &log_config);

    // __test_objs = MALLOC0(sizeof(linklist_test_obj_t) * TEST_OBJ_COUNT);
    // for (i = 0; i < TEST_OBJ_COUNT; i++) {
    //     debug_name_setf(&__test_objs[i], "linklist_test_obj%d", i);
    //     __test_objs[i].id = i;
    //     __test_objs[i].int1 = rand32();
    //     __test_objs[i].int2 = rand32();
    //     __test_objs[i].blob = rand_bytes(2, sizeof(__test_objs[i].blob));
    //     __test_objs[i].is_in_list = false;
    // }

    linklist_t linklist;
    linklist_config_t ll_config = {
        .auto_expand = true,
        .log = &__log,
    };
    linklist_init(&linklist, &ll_config);

    linklist_test_action_t action;
    for (int irun = 0; irun < TEST_RUN_COUNT; irun++) {
        __test_objs[irun] = MALLOC0(sizeof(linklist_test_obj_t) * TEST_OBJ_COUNT);
        for (i = 0; i < TEST_OBJ_COUNT; i++) {
            debug_name_setf(&__test_objs[i], "linklist_test_obj%d", i);
            __test_objs[irun][i].id = i;
            __test_objs[irun][i].int1 = rand32();
            __test_objs[irun][i].int2 = rand32();
            __test_objs[irun][i].blob = rand_bytes(2, sizeof(__test_objs[irun][i].blob));
            __test_objs[irun][i].is_in_list = false;
        }
        
        component_info(&__log, "starting test run %d of %d", irun + 1, TEST_RUN_COUNT);
        for (int i = 0; i < TEST_OBJ_COUNT; i++) {
            uint32_t start_capacity = linklist.base.capacity;
            linklist_test_obj_t *obj = &__test_objs[irun][i];

            if (obj->is_in_list) {
                __test_begin(test, "REMOVE: item %d from linklist", i);
                container_size_t removed = linklist_remove_all(&linklist, &__test_objs[i]);
                if (removed == 1) {
                    obj->is_in_list = false;
                    __test_pass(test, "successfully removed item %d from linklist", i);
                } else {
                    __test_error(test, CODE_TEST_FAIL, "failed to remove item %d from linklist, expected 1 but got %d", i, removed);
                }
            } else {
                if (linklist.count > 0) {
                    action = rand_rangeu32(LINKLIST_TEST_ACTION_PUSH, LINKLIST_TEST_ACTION_INSERT_AFTER);
                } else {
                    action = rand_rangeu32(LINKLIST_TEST_ACTION_PUSH, LINKLIST_TEST_ACTION_ENQUEUE);
                }
                
                if (action == LINKLIST_TEST_ACTION_PUSH) {
                    __test_begin(test, "PUSH: item %d into linklist", i);
                    if_try(linklist_push(&linklist, &__test_objs[i], 0)) {
                        obj->is_in_list = true;
                        __test_pass(test, "successfully pushed item %d into linklist", obj->id);
                    } else {
                        __test_error(test, _os_code, "failed to insert item %d into linklist", obj->id);
                    }
                } else if (action == LINKLIST_TEST_ACTION_POP) {
                    __test_begin(test, "POP: item from linklist");
                    if (linklist.count == 0) {
                        component_verbose(&__log, "linklist is empty, skipping dequeue action");
                        continue;
                    }
                    linklist_test_obj_t *item = linklist_pop(&linklist, NULL);
                    if (item == NULL) {
                        __test_error(test, CODE_TEST_FAIL, "failed to pop item from linklist");
                    } else {
                        item->is_in_list = false;
                        __test_pass(test, "successfully popped item %d from linklist", item->id);
                    }
                } else if (action == LINKLIST_TEST_ACTION_ENQUEUE) {
                    __test_begin(test, "ENQUEUE: item %d into linklist", i);
                    if_try(linklist_enqueue(&linklist, &__test_objs[i], 0)) {
                        obj->is_in_list = true;
                        __test_pass(test, "successfully enqueued item %d into linklist", obj->id);
                    } else {                        
                        __test_error(test, CODE_TEST_FAIL, "failed to enqueue item %d into linklist", obj->id);
                    }
                } else if (action == LINKLIST_TEST_ACTION_DEQUEUE) {
                    if (linklist.count == 0) {
                        component_verbose(&__log, "linklist is empty, skipping dequeue action");
                        continue;
                    }
                    __test_begin(test, "DEQUEUE: item from linklist");
                    linklist_test_obj_t *item = linklist_dequeue(&linklist, NULL);
                    if (item == NULL) {
                        __test_error(test, CODE_TEST_FAIL, "failed to dequeue item from linklist");
                    } else {
                        item->is_in_list = false;
                        __test_pass(test, "successfully dequeued item %d from linklist", item->id);
                    }
                } else if (action == LINKLIST_TEST_ACTION_INSERT_BEFORE) {
                    linklist_test_obj_t *before = linklist_get_random_item(&linklist);
                    if (before == NULL) {
                        __test_error(test, CODE_TEST_FAIL, "failed to get random item for insert before action");
                        continue;
                    }
                    __test_begin(test, "INSERT_BEFORE: item %d before random item %d in linklist", obj->id, before->id);
                    linked_item_t *result = linklist_insert_before(&linklist, before, obj);

                    if (result == NULL) {
                        __test_error(test, CODE_TEST_FAIL, "failed to insert item %d before item %d in linklist", obj->id, before->id);
                    } else {
                        obj->is_in_list = true;
                        __test_pass(test, "successfully inserted item %d before item %d in linklist", obj->id, before->id);
                    }
                } else if (action == LINKLIST_TEST_ACTION_INSERT_AFTER) {
                    linklist_test_obj_t *after = linklist_get_random_item(&linklist);
                    if (after == NULL) {
                        __test_error(test, CODE_TEST_FAIL, "failed to get random item for insert before action");
                        continue;
                    }
                    __test_begin(test, "INSERT_AFTER: item %d after random item %d in linklist", obj->id, after->id);
                    linked_item_t *result = linklist_insert_after(&linklist, after, obj);
                    if (result == NULL) {
                        __test_error(test, CODE_TEST_FAIL, "failed to insert item %d after item %d in linklist", obj->id, after->id);
                    } else {
                        obj->is_in_list = true;
                        __test_pass(test, "successfully inserted item %d after item %d in linklist", obj->id, after->id);
                    }
                } else {
                    test->total++;
                    __test_error(test, CODE_TEST_FAIL, "unknown action %d", action);
                }
            }

            if (linklist.base.capacity != start_capacity) {
                component_info(&__log, "EXPAND: linklist capacity changed from %d to %d after action %d on item %d", 
                    start_capacity, linklist.base.capacity, action, i);
            }
        }
    }

    for (int irun = 0; irun < TEST_RUN_COUNT; irun++) {
        for (i = 0; i < TEST_OBJ_COUNT; i++) {
            FREE(__test_objs[irun][i].blob);
        }
        FREE(__test_objs[irun]);
    }

    len_t mem_end = mem->stats->total.available;
    int64_t mem_diff = mem_end - mem_start;

    if (mem_diff != 0) {
        component_error(&__log, CODE_MEM_LEAK, "MEMORY: %s - memory usage changed by %ld bytes", __func__, mem_diff);
    } else {
        component_info(&__log, "MEMORY: %s - no change in memory usage", __func__);
    }

    cr_endv(test);
}

#include "t3/io/irq.h"
#include "t3/io/controls.h"
#include "t3/core/log.h"
#include "t3/containers/pool.h"


#if OS_CAPS_AND(IO_GPIO, IO_CONTROLS)





#define ROT_DEBOUNCE_RATE_MS 100.0
#define BTN_DEBOUNCE_RATE_MS 100.0

#define CTRL_IRQ_ALL_EVENTS GPIO_LEVEL_HIGH | GPIO_LEVEL_LOW | GPIO_EDGE_RISE | GPIO_EDGE_FALL

static bool __ext_clk = false;
ctrl_mgr_t ctrl_mgr;
static ticks_t __ctrl_mgr_last_update = 0;
static idgen_t __ctrl_idgen = { .__next_id = 1 };
static pool_t *__ctrl_logs = NULL;

void ctrl_mgr_init(board_t *board, ctrl_mgr_config_t *config) {
    if (config == NULL) {
        config = &CTRL_MGR_CONFIG();
    }
    
    ctrl_mgr.ctrls = NULL;
    ctrl_mgr.nctrls = 0;
    ctrl_mgr.update_interval = config->update_interval;
    __ctrl_logs = config->ctrl_logs;

    // ctrl_mgr.nirq_reg = 0;
#if OS_CAPS(IO_IRQ)
    ctrl_mgr.irq_enabled = config->enable_irq;
    if (config->enable_irq) {
        // ctrl_mgr.irq_reg = mem->alloc(sizeof(ctrl_irq_reg_t) * board->io_pin_cnt);
        arraylist_config_t cfg = ARRAYLIST_CONFIG();
        cfg.init_capacity = config->control_count_hint;
        cfg.item_type.datatype = DATATYPE_OBJECT;
        cfg.item_type.size_hint = sizeof(ctrl_irq_reg_t);
        cfg.item_init.prealloc = true;
        arraylist_init(&ctrl_mgr.irq_reg_list, &cfg);
    } else {
        // ctrl_mgr.irq_reg = NULL;
    }
#endif
    ctrl_mgr.clock = config->clock;
    if (ctrl_mgr.clock == NULL) {
        ctrl_mgr.clock = stopwatch_create(TIME_PREC_S, true);
    } else {
        __ext_clk = true;
    }
}

void ctrl_mgr_update() {
    if (!__ext_clk) {
        stopwatch_update(ctrl_mgr.clock);
    }

    if (ctrl_mgr.update_interval > 0 && (ctrl_mgr.clock->ticks - __ctrl_mgr_last_update) < ctrl_mgr.update_interval) {
        return;
    }

    __ctrl_mgr_last_update = ctrl_mgr.clock->ticks;
    
    for (uint8_t i = 0; i < ctrl_mgr.nctrls; i++) {
        // TODO: should we skip update for controls that use IRQ?
        ctrl_update_mode_t update_mode = ctrl_get_update_mode(ctrl_mgr.ctrls[i]);
        if (update_mode == CTRL_UPDATE_MODE_NONE) {
            // no update handler set, skip
            warn("ctrl_mgr_update: ctrl %s has no update handler set", ctrl_mgr.ctrls[i]->debug_name);
            continue;
        } else if (update_mode == CTRL_UPDATE_MODE_MGR) {
            if (ctrl_mgr.ctrls[i]->update == NULL) {
                error(CODE_NULL_REF, "ctrl_mgr_update: ctrl->update is NULL for ctrl %d", ctrl_mgr.ctrls[i]->id);
                continue;
            }
            ctrl_mgr.ctrls[i]->update(ctrl_mgr.ctrls[i]);
        }
    }
}

void __ctrl_reg(ctrl_t *ctrl) {
    if (ctrl->id == 0) {
        ctrl->id = idgen_next(&__ctrl_idgen);
    }

    ctrl_mgr.ctrls = mem->realloc(ctrl_mgr.ctrls, sizeof(ctrl_t*) * (ctrl_mgr.nctrls + 1));

    if (ctrl_mgr.ctrls != NULL) {
        ctrl_mgr.ctrls[ctrl_mgr.nctrls] = ctrl;
        ctrl_mgr.nctrls++;
    }
}

static bool __is_ctrl_registered(ctrl_t *ctrl) {
    for (uint8_t i = 0; i < ctrl_mgr.nctrls; i++) {
        if (ctrl_mgr.ctrls[i] == ctrl) {
            return true;
        }
    }
    return false;
}

void __ctrl_unreg(ctrl_t *ctrl) {
    // TODO: need controls to be able to unregister themselves when no longer needed
    // the container for controls should probably be upgraded to an arratlist or something

    if (ctrl->log != NULL) {
        pool_try_return(__ctrl_logs, ctrl->log);
        ctrl->log = NULL;
    }
}


static char *__ctrl_type_names[CTRL_TYPE_CUSTOM + 1] = {
    [CTRL_TYPE_BTN] "btn",
    [CTRL_TYPE_POT] "pot",
    [CTRL_TYPE_POT2] "pot2",
    [CTRL_TYPE_ROT] "rot",
    [CTRL_TYPE_SW2] "sw2",
    [CTRL_TYPE_SW3] "sw3",
    [CTRL_TYPE_JOY2] "joy2",
    [CTRL_TYPE_CUSTOM] "custom",
};

static void __ctrl_update_trigger_handler(event_args_t *eargs) {
    ctrl_t *ctrl = eargs->state;
    if (ctrl != NULL && ctrl->update != NULL) {
        ctrl->update(ctrl);
    } else {
        error(CODE_NULL_REF, "ctrl_update_trigger_handler: ctrl is NULL or update handler is not set");
    }
}

static void __ctrl_init(ctrl_t *self, ctrl_type_t ctrl_type, void *impl, ctrl_update_handler_d update, ctrl_config_t *config) {
    if (config == NULL) {
        // should never be...
        config = &CTRL_CONFIG();
    }
    
    self->impl = impl;
    self->id = idgen_next(&__ctrl_idgen);
    self->prop = config->prop;
    self->use_value_cache = config->use_value_cache;
    self->use_irq = config->use_irq;
    self->ctrl_type = ctrl_type;
    self->update = update;
    self->update_trigger = config->update_trigger;

    if (self->update_trigger != NULL) {
        if (self->use_irq) {
            error(CODE_INVALID_STATE, "ctrl_init: update_trigger is set but use_irq is true");
            self->use_irq = false; // disable IRQ if update_trigger is set
        }
        
        if (self->update == NULL) {
            error(CODE_NULL_REF, "ctrl_init: update handler is NULL but update_trigger is set");
        }
        event_subscribe(self->update_trigger, __ctrl_update_trigger_handler, self);
    }
    
    char *container_type_str = __ctrl_type_names[ctrl_type];

    if (strnlen(config->debug_name, sizeof(config->debug_name)) > 0) {
        debug_name_set(self, config->debug_name);
    } else {
        // generate a name based on the container type and id
        void *name_end = MEMCCPY(self->debug_name, container_type_str, 0, sizeof(self->debug_name));
        itoa(self->id, name_end - 1, 10);
    }

#if OS_CAPS(CORE_LOG)
    self->log = config->log;

    if (self->log == NULL && __ctrl_logs != NULL) {
        self->log = pool_take(__ctrl_logs);
    }

    if (config->log_config != NULL) {
        // TODO: use container type name for tag?
        config->log_config->tag = container_type_str;

        if (self->log != NULL) {
            component_log_init(self->log, self, self->debug_name, config->log_config);
        } else {
            self->log = component_log_create(self, self->debug_name, config->log_config);
        }
    }
#endif
    
    __ctrl_reg(self);
}

ctrl_update_mode_t ctrl_get_update_mode(ctrl_t *ctrl) {
    if (ctrl == NULL) {
        error(CODE_NULL_REF, "ctrl_get_update_mode: ctrl is NULL");
        return CTRL_UPDATE_MODE_NONE;
    }
    if (ctrl->use_irq && ctrl_mgr.irq_enabled) {
        return CTRL_UPDATE_MODE_IRQ;
    } else if (ctrl->update_trigger != NULL) {
        return CTRL_UPDATE_MODE_EVENT;
    } else if (ctrl->update != NULL) {
        return CTRL_UPDATE_MODE_MGR;
    } else {
        return CTRL_UPDATE_MODE_NONE;
    }
}


#if OS_CAPS(IO_IRQ)

// void __ctrl_irq_handler(pin_number_t gpio, io_event_t mask) {
//     if (ctrl_mgr.irq_enabled && ctrl_mgr.irq_reg != NULL) {
//         ctrl_irq_reg_t *reg = &ctrl_mgr.irq_reg[gpio];
//         if (reg->ctrl != NULL && reg->callback != NULL && (mask & reg->event_mask) > 0) {
//             ctrl_mgr.irq_reg[gpio].callback(ctrl_mgr.irq_reg[gpio].ctrl, mask);
//         } else {
//             ctrl_error(CODE_IRQ_ERROR, "ctrl_irq[%i] triggered without proper reg", gpio);
//         }
//     } else {
//         ctrl_error(CODE_IRQ_ERROR, "ctrl_irq triggered while irq disabled");
//         // TODO: unreg irq? assume it's a leak?
//     }
// }

static bool __ctrl_irq_reg_compare_predicate(void *value, void *args) {
    ctrl_irq_reg_t *reg = value;
    pin_number_t *pin_num = args;
    return reg->pin_num == *pin_num;
}

void __gpio_irq_handler(event_args_t *eargs) {
    if (ctrl_mgr.irq_enabled) {
        gpio_irq_event_args_t *irq_args = eargs->args;
        irq_t *irq = (irq_t*)eargs->sender;
        io_pin_t *pin = irq_args->pin;
        ctrl_irq_reg_t *reg = container_find_first(&ctrl_mgr.irq_reg_list.base, ITERATOR_TARGET_ITEM_VALUE, __ctrl_irq_reg_compare_predicate, &pin->pin_num);
        // ctrl_irq_reg_t *reg = &ctrl_mgr.irq_reg[pin->pin_num];

        if (reg->ctrl != NULL && reg->callback != NULL && (irq_args->event_mask & reg->event_mask) > 0) {
            reg->callback(reg->ctrl, irq_args->event_mask);
            // ctrl_mgr.irq_reg[pin->pin_num].callback(ctrl_mgr.irq_reg[pin->pin_num].ctrl, irq_args->event_mask);
        } else {
            error(CODE_IRQ_ERROR, "ctrl_irq[%i] triggered without proper reg", pin->pin_num);
        }
    } else {
        error(CODE_IRQ_ERROR, "ctrl_irq triggered while irq disabled");
        // TODO: unreg irq? assume it's a leak?
    }
}


code_t __ctrl_reg_irq(ctrl_t *ctrl, pin_number_t pin_num, ctrl_irq_callbak_d callback, io_event_t event_mask) {
    validatec(ctrl != NULL, CODE_NULL_REF);
    
    ctrl_impl_t *self = ctrl->impl;
        
    if (ctrl_mgr.irq_enabled) {
        ctrl_irq_reg_t *reg = container_find_first(&ctrl_mgr.irq_reg_list.base, ITERATOR_TARGET_ITEM_VALUE, __ctrl_irq_reg_compare_predicate, &pin_num);
        bool already_exists = reg != NULL;
        
        if (already_exists) {
            ctrl_warn("overwriting existing ctrl_irq[%i]", pin_num);
        } else {
            if (ctrl_mgr.irq_reg_list.count < ctrl_mgr.irq_reg_list.base.capacity) {
                // ctrl_irq_reg items should be preallocated, so grab the next available item
                reg = ctrl_mgr.irq_reg_list.base.items[ctrl_mgr.irq_reg_list.count].value;
            } else {
                // if we run out of preallocated items, we just allocate a new one and expand the list
                // TODO: should we preallocate more items here or just alloc one by one at this point?
                reg = mem->alloc(sizeof(ctrl_irq_reg_t));
            }
        }

        // TODO: pass overwrite flag into function?
        // if (ctrl_mgr.irq_reg[pin_num].ctrl != NULL) {
        //     ctrl_warn("overwriting existing ctrl_irq[%i]", pin_num);
        // }

        irq_t *irq = board_get_gpio_irq(&BOARD_LOCAL, pin_num);

        if (irq == NULL) {
            return ctrl_error(CODE_NOT_FOUND, "gpio[%i] does not have irq", pin_num);
        }

        reg->ctrl = ctrl;
        reg->callback = callback;
        reg->event_mask = event_mask;
        reg->pin_num = pin_num;
        if (!already_exists) {
            arraylist_add(&ctrl_mgr.irq_reg_list, reg);
        }

        // ctrl_mgr.irq_reg[pin_num].ctrl = ctrl;
        // ctrl_mgr.irq_reg[pin_num].callback = callback;
        // ctrl_mgr.irq_reg[pin_num].event_mask = event_mask;

        event_manager_subscribe(&irq->events, &IRQ_EVENT_GPIO, &__gpio_irq_handler, NULL);
        irq_enable(irq);

        // if (ctrl_mgr.nirq_reg == 0) {
        //     io_irq_configure(pin_num, event_mask, true, &__ctrl_irq_handler);
        // } else {
        //     io_irq_set_enabled(pin_num, event_mask, true);
        // }
        // ctrl_mgr.nirq_reg++;

        return CODE_SUCCESS;
    } else {
        return ctrl_error(CODE_IRQ_ERROR, "attempt to register irq[%i] event while ctrl_irq disabled", pin_num);
    }
}

code_t __ctrl_unreg_irq(ctrl_t *ctrl, pin_number_t pin_num) {
    validatec(ctrl != NULL, CODE_NULL_REF);
    ctrl_impl_t *self = ctrl->impl;
    
    if (ctrl_mgr.irq_enabled) {
        ctrl_irq_reg_t *reg = container_find_first(&ctrl_mgr.irq_reg_list.base, ITERATOR_TARGET_ITEM_VALUE, __ctrl_irq_reg_compare_predicate, &pin_num);

        if (reg == NULL) {
            return ctrl_error(CODE_NOT_FOUND, "ctrl_irq[%i] not registered", pin_num);
        }
        
        try(arraylist_remove(&ctrl_mgr.irq_reg_list, reg));
        
        // if (ctrl_mgr.irq_reg[pin_num].ctrl != NULL && ctrl_mgr.irq_reg[pin_num].ctrl->id == ctrl->id) {
            // ctrl_mgr.irq_reg[pin_num].ctrl = NULL;
            // ctrl_mgr.irq_reg[pin_num].callback = NULL;
            // ctrl_mgr.nirq_reg--;

            if (ctrl_mgr.irq_reg_list.count == 0) {
                io_irq_configure(pin_num, CTRL_IRQ_ALL_EVENTS, false, NULL);
            } else {
                io_irq_set_enabled(pin_num, CTRL_IRQ_ALL_EVENTS, false);
            }

            return CODE_SUCCESS;
        // } else {
        //     return ctrl_error(CODE_NOT_FOUND, "ctrl_irq[%i] not registered to ctrl[%i]", pin_num, ctrl->id);
        // }
    } else {
        return ctrl_error(CODE_IRQ_ERROR, "attempt to register irq[%i] event while ctrl_irq disabled", pin_num);
    }
}

#endif


//**** BUTTON ****//
bool __btn_get_pressed(void *owner) {
    btn_ctrl_t *self = owner;
    if (self->base.use_value_cache) {
        return self->input->last_read_value == self->input->active_high;
    } else {
        return self->input->is_active.get(self->input);
    }
}

bool __btn_was_pressed(void *owner) {
    btn_ctrl_t *self = owner;
    
    return self->was_held;
}

void __btn_update(ctrl_t *ctrl) {
    btn_ctrl_t *self = ctrl->impl;

    if (self->base.use_irq) {
        ctrl_warn("btn_ctrl%d is using IRQ but also being updated, this is not recommended", self->base.id);
    }

    if (self->debounce.base > 0) {
        time_base_t elapsed = time_convert(stopwatch_ticks_elapsed(ctrl_mgr.clock, self->last_change), TIME_PREC_TICKS, TIME_PREC_MS);
        time_base_t debounce = time_convert(self->debounce.base, self->debounce.prec, TIME_PREC_MS);
        if (elapsed < debounce) {
            return;
        }
    }

    self->is_held = self->is_pressed.invoke(self);
    
    if (!self->was_held && self->is_held && !self->was_pressed) {
        self->was_pressed = true;
        self->last_change = ctrl_mgr.clock->ticks;
        event_emit(&self->on_pressed, self, NULL);
    } else {
        self->was_pressed = false;
    }

    if (self->was_held && !self->is_held && !self->was_released) {
        self->was_released = true;
        self->last_change = ctrl_mgr.clock->ticks;
        event_emit(&self->on_released, self, NULL);
    } else {
        self->was_released = false;
    }

    self->was_held = self->is_held;

    if (ctrl->prop != NULL) {
        prop_set_bool(ctrl->prop, __btn_get_pressed(self));
    }
}

// TODO: controls should either use IRQ for updates, or update polling, but not both
code_t __btn_press_irq_handler(ctrl_t *ctrl, uint32_t mask) {
    btn_ctrl_t *self = ctrl->impl;

    if (!ctrl->use_irq) {
        ctrl_warn("ctrl%d is not using IRQ but ended up inside IRQ handler", ctrl->id);
    }
    
    code_t result = CODE_SUCCESS;
    if (ctrl != NULL) {
        if (ctrl->ctrl_type == CTRL_TYPE_BTN) {
            btn_ctrl_t *btn = ctrl->impl;
            __btn_update(ctrl);
            return CODE_SUCCESS;
            
            // bool high = (mask & GPIO_EDGE_RISE) == GPIO_EDGE_RISE;
            // if (ctrl->prop != NULL) {
            //     prop_set_bool(ctrl->prop, __btn_get_pressed(btn));
            // }
            // if (btn->input->active_high == high) {
            //     event_emit(&btn->on_pressed, btn, NULL);
            // } else {
            //     event_emit(&btn->on_released, btn, NULL);
            // }
        } else {
            result = ctrl_error(CODE_INVALID_TYPE, "btn_press expected btn_ctrl_t but got %i", ctrl->ctrl_type);
        }
    } else {
        result = ctrl_error(CODE_NOT_FOUND, "btn_press but no ctrl registered");
    }

    
    return result;

    // code_t result = CODE_SUCCESS;
    // if (ctrl != NULL) {
    //     if (ctrl->ctrl_type == CTRL_TYPE_BTN) {
    //         btn_ctrl_t *btn = ctrl->impl;
    //         bool high = (mask & GPIO_EDGE_RISE) == GPIO_EDGE_RISE;
    //         if (ctrl->prop != NULL) {
    //             prop_set_bool(ctrl->prop, __btn_get_pressed(btn));
    //         }
    //         if (btn->input->active_high == high) {
    //             event_emit(&btn->on_pressed, btn, NULL);
    //         } else {
    //             event_emit(&btn->on_released, btn, NULL);
    //         }
    //     } else {
    //         result = ctrl_error(CODE_INVALID_TYPE, "btn_press expected btn_ctrl_t but got %i", ctrl->ctrl_type);
    //     }
    // } else {
    //     result = ctrl_error(CODE_NOT_FOUND, "btn_press but no ctrl registered");
    // }
    // return result;
}

code_t btn_init(btn_ctrl_t *self, io_pin_t *pin, btn_ctrl_config_t *config) {
    validate(self != NULL);
    validate(pin != NULL);
    
    if (config == NULL) {
        config = &BTN_CTRL_CONFIG();
    }

    __ctrl_init(&self->base, CTRL_TYPE_BTN, self, __btn_update, &config->base);
    
    self->last_change = 0;
    self->input = pin;
    self->is_pressed.owner = self;
    self->is_pressed.invoke = &__btn_get_pressed;

    bool active_high = self->input->active_high;
    if (config->active_high.has_value) {
        active_high = config->active_high.value;
    }
    io_pin_config_in(self->input, IO_PIN_FUNC_GPIO, active_high ? IO_PULL_DOWN : IO_PULL_UP, active_high);

    // initialize the state of the input in case this is the first time it's being read
    self->input->last_read_value = self->input->value.get(self->input);
    self->was_held = self->input->last_read_value == self->input->active_high;
    self->is_held = self->was_held;
    self->was_pressed = false;
    self->was_released = false;
    
    event_init(&self->on_pressed);
    event_init(&self->on_released);

    if (self->base.prop != NULL) {
        if (self->base.prop->datatype != DATATYPE_BOOL) {
            ctrl_warn("btn_ctrl prop datatype is not BOOL, setting to BOOL");
            self->base.prop->datatype = DATATYPE_BOOL;
        }
        bool value = __btn_get_pressed(self);
        prop_set_value(self->base.prop, &value, sizeof(value));
    }
    
    if (self->base.use_irq) {
        __ctrl_reg_irq(&self->base, pin->pin_num, __btn_press_irq_handler, GPIO_EDGE_RISE | GPIO_EDGE_FALL);
    }

    return CODE_SUCCESS;
}

void btn_dispose(btn_ctrl_t *self) {
    __ctrl_unreg_irq(&self->base, self->input->pin_num);
}



//**** POTENTIOMETER ****//
float invoke_ctrl_pot(bound_func_pot_t *bfunc) {
    return bfunc->invoke(bfunc->owner);
}

float pot_get_value(pot_ctrl_t *self) {
    if (self->alg != NULL) {
        return self->range.x + (((self->range.y - self->range.x) * algf_calc(self->alg, self->input->get_value(self->input))));    
    } else {
        return self->range.x + (((self->range.y - self->range.x) * self->input->get_value(self->input)));    
    }
}

static void __pot_update(ctrl_t *ctrl) {
    pot_ctrl_t *self = ctrl->impl;
    float last_value = self->input->last_value;
    float value = pot_get_value(self);
    if (value < (self->range.x + self->snap_range.x)) {
        value = self->range.x;
    } else if (value > (self->range.y - self->snap_range.y)) {
        value = self->range.y;
    }
#if OS_CAPS(CORE_EVENTS)
    float change = fabsf(value - last_value);
    if (fabsf(change) > self->change_threshold) {
        float_changed_event_args_t args = { .prev_value = last_value, .new_value = value };
        event_emit(&self->on_change, self, &args);
    }
#endif
    if (ctrl->prop != NULL) {
        prop_set_float(ctrl->prop, value);
    }
}

pot_ctrl_t *pot_init(pot_ctrl_t *self, input_adc_t *input, pot_ctrl_config_t *config) {
    if (config == NULL) {
        pot_ctrl_config_t tmp = POT_CTRL_CONFIG();
        config = &tmp;
    }

    if (config->base.use_irq) {
        ctrl_warn("pot_ctrl does not support irq, setting to false");
        config->base.use_irq = false;
    }

    __ctrl_init(&self->base, CTRL_TYPE_POT, self, __pot_update, &config->base);

    self->input = input;
    self->alg = config->alg;
    self->range.x = config->range.x;
    self->range.y = config->range.y;
    self->snap_range.x = config->snap_range.x;
    self->snap_range.y = config->snap_range.y;
    self->change_threshold = config->change_threshold;
    self->get_value.owner = self;
    self->get_value.invoke = &pot_get_value;

    event_init(&self->on_change);

    if (self->range.y <= self->range.x) {
        ctrl_warn("pot_ctrl range is invalid, setting to default range");
        self->range.x = 0.0f;
        self->range.y = 1.0f;
    }

    if (self->snap_range.x > (self->range.y - self->range.x)) {
        ctrl_warn("pot_ctrl snap_range.x is invalid, setting to default");
        self->snap_range.x = POT_CTRL_SNAP_RANGE_DEFAULT;
    }
    if (self->snap_range.y > (self->range.y - self->range.x)) {
        ctrl_warn("pot_ctrl snap_range.y is invalid, setting to default");
        self->snap_range.y = POT_CTRL_SNAP_RANGE_DEFAULT;
    }

    if (self->base.prop != NULL) {
        if (self->base.prop->datatype != DATATYPE_FLOAT32) {
            ctrl_warn("pot_ctrl prop datatype is not FLOAT32, setting to FLOAT32");
            self->base.prop->datatype = DATATYPE_FLOAT32;
        }
        __pot_update(&self->base);
    }
    
    return self;
}




//**** POTENTIOMETER 2-GANG ****//
static void __pot2_update(ctrl_t *ctrl) {
    pot2_ctrl_t *self = ctrl->impl;

    // TODO: since these sub-contols are registered, they should already have been updated
    // see comment in joy2_init, main concern is that their update function is called either
    // prior to the parent update, or not at all and it is the parents responsibility to
    // update them...
    // __pot_update(&self->pot_f.base, clock);
    // __pot_update(&self->pot_r.base, clock);
}

code_t pot2_init(pot2_ctrl_t *self, input_adc_t *input_f, input_adc_t *input_r, pot2_ctrl_config_t *config) {
    if (config == NULL) {
        config = &POT2_CTRL_CONFIG();
    }

    pot_init(&self->pot_f, input_f, &config->pot_f);
    pot_init(&self->pot_r, input_r, &config->pot_r);

    __ctrl_init(&self->base, CTRL_TYPE_POT2, self, __pot2_update, &config->base);

    self->mode = config->mode;
    
    event_init(&self->on_change);
    self->get_value.owner = self;
    self->get_value.invoke = &pot2_get_value;

    if (self->base.prop != NULL) {
        if (self->base.prop->datatype != DATATYPE_ARRAY) {
            ctrl_warn("pot2_ctrl prop datatype is not VECTOR2, setting to VECTOR2");
            self->base.prop->datatype = DATATYPE_VECTOR2;
        }
        __pot_update(&self->base);
    }

    return CODE_SUCCESS;
}

vector2_t pot2_get_value(pot2_ctrl_t *self) {
    vector2_t value = {0, 0};
    if (self->mode == DUAL_GANG_FORWARD_REVERSE) {
        value.x = self->pot_f.get_value.invoke(self->pot_f.get_value.owner);
        value.y = self->pot_r.get_value.invoke(self->pot_r.get_value.owner);
    } else if (self->mode == DUAL_GANG_REVERSE_FORWARD) {
        value.y = self->pot_f.get_value.invoke(self->pot_f.get_value.owner);
        value.x  = self->pot_r.get_value.invoke(self->pot_r.get_value.owner);
    } else {
        ctrl_error(CODE_INVALID_TYPE, "pot2_ctrl mode %u is invalid", self->mode);
    }
    return value;
}




//**** 2-WAY SWITCH ****//
bool sw2_get_value(sw2_ctrl_t *self) {
    if (self->base.use_value_cache) {
        return self->input->last_read_value == self->input->active_high;
    } else {
        return self->input->is_active.get(self->input);
    }

    // return self->input->value.get(self->input);
}

void __sw2_update(ctrl_t *ctrl) {
    if (ctrl->prop != NULL) {
        sw2_ctrl_t *self = ctrl->impl;
        bool is_active = sw2_get_value(self);

#if OS_CAPS(CORE_EVENTS)
        if (is_active && !self->was_active) {
            event_emit(&self->on_activated, self, NULL);
            self->last_change = ctrl_mgr.clock->ticks;
            event_emit(&self->on_change, self, NULL);
        } else if (!is_active && self->was_active) {
            event_emit(&self->on_deactivated, self, NULL);
            self->last_change = ctrl_mgr.clock->ticks;
            event_emit(&self->on_change, self, NULL);
        }
#endif
        self->was_active = is_active;

        prop_set_bool(ctrl->prop, is_active);
    }
}

code_t __sw2_changed_irq_handler(ctrl_t *ctrl, uint32_t mask) {
    __sw2_update(ctrl);

    // if (ctrl->prop != NULL) {
    //     sw2_ctrl_t *self = ctrl->impl;
    //     prop_set_bool(ctrl->prop, sw2_get_value(self));
    // }
}

sw2_ctrl_t *sw2_init(sw2_ctrl_t *self, io_pin_t *input, sw2_ctrl_config_t *config) {
    if (config == NULL) {
        sw2_ctrl_config_t tmp = SW2_CTRL_CONFIG();
        config = &tmp;
    }

    __ctrl_init(&self->base, CTRL_TYPE_SW2, self, __sw2_update, &config->base);
    
    self->input = input;
    self->get_value.owner = self;
    self->get_value.invoke = &sw2_get_value;

#if OS_CAPS(CORE_EVENTS)
    event_init(&self->on_activated);
    event_init(&self->on_deactivated);
    event_init(&self->on_change);
#endif

    bool active_high = self->input->active_high;
    if (config->active_high.has_value) {
        active_high = config->active_high.value;
    }
    io_pin_config_in(input, IO_PIN_FUNC_GPIO, active_high ? IO_PULL_DOWN : IO_PULL_UP, active_high);

    if (self->base.prop != NULL) {
        if (self->base.prop->datatype != DATATYPE_BOOL) {
            ctrl_warn("rot_ctrl prop datatype is not BOOL, setting to BOOL");
            self->base.prop->datatype = DATATYPE_BOOL;
        }
    }

    if (self->base.use_irq) {
        __ctrl_reg_irq(&self->base, input->pin_num, __sw2_changed_irq_handler, GPIO_EDGE_FALL);
    }

    return self;
}


//**** ROTARY ENCODER ****//
void __rot_update_value(rot_ctrl_t *self, ticks_t now) {
    bool a_active = self->base.use_value_cache ? 
        self->a->last_read_value == self->a->active_high : self->a->is_active.get(self->a);
        
    if (a_active) {
        bool b_active = self->base.use_value_cache ? 
            self->b->last_read_value == self->b->active_high : self->b->is_active.get(self->b);

        self->dir = a_active == b_active ? -1 : 1;
        self->last_change = now;
        if (self->base.prop != NULL) {
            prop_set_int8(self->base.prop, self->dir);
        }
        event_emit(&self->on_rotate, self, NULL);
    }
}

void __rot_update(ctrl_t *ctrl) {
    rot_ctrl_t *self = ctrl->impl;
    ticks_t now = hal_get_ticks(); 
    // time_base_t elapsed = time_convert(now - self->last_change, TIME_PREC_TICKS, TIME_PREC_MS);
    ticks_t elapsed = now - self->last_change;
    if (elapsed > self->debounce) {
        __rot_update_value(self, now);

        // bool a_active = self->a->is_active.get(self->a);
        // if (a_active) {
        //     self->dir = a_active == self->b->is_active.get(self->b) ? -1 : 1;
        //     self->last_change = stopwatch_now(clock);
        //     if (ctrl->prop != NULL) {
        //         prop_set_int8(ctrl->prop, self->dir);
        //     }
        //     event_emit(&self->on_rotate, self, NULL);
        // }
    }
}

code_t __rot_changed_irq_handler(ctrl_t *ctrl, uint32_t mask) {
    // TODO: shouldn't this be able to simply call __rot_update?
    __rot_update(ctrl);
    return CODE_SUCCESS;

    // code_t result = CODE_SUCCESS;
    // if (ctrl != NULL) {
    //     if (ctrl->ctrl_type == CTRL_TYPE_ROT) {
    //         rot_ctrl_t *self = ctrl->impl;
    //         __rot_update_value(self);
            
    //         // ticks_t now = hal_get_ticks(); 
    //         // ticks_t te = now - self->last_change; //stopwatch_ticks_elapsed(ctrl_mgr.clock, self->last_change);
    //         // time_base_t elapsed = time_convert(te, TIME_PREC_TICKS, TIME_PREC_MS);
    //         // // ctrl_debug("irq: (%li - %li) ticks=%li, elapsed=%lfms", ctrl_mgr.clock->ticks, self->last_change, te, elapsed);
            
    //         // if (elapsed > ROT_DEBOUNCE_RATE_MS) {
    //         //     __rot_update_value(self);

    //         //     // self->last_change = now;
    //         //     // int8_t dir = self->a->value.get(self->a) == self->b->value.get(self->b) ? -1 : 1;

    //         //     // self->dir = dir;

    //         //     // if (ctrl->prop != NULL) {
    //         //     //     prop_set_value(ctrl->prop, &self->dir, sizeof(self->dir));
    //         //     // }
                
    //         //     // event_emit(&self->on_rotate, self, NULL);
    //         // }
    //     } else {
    //         ctrl_impl_t *self = ctrl->impl;
    //         result = ctrl_error(CODE_INVALID_TYPE, "rot_changed expected rot_ctrl_t but got %i", ctrl->ctrl_type);
    //     }
    // } else {
    //     result = error(CODE_NOT_FOUND, "rot_changed but no ctrl registered");
    // }
    // return result;
}

rot_ctrl_t *rot_init(rot_ctrl_t *self, io_pin_t *a, io_pin_t *b, io_pin_t *sw, rot_ctrl_config_t *config) {
    if (config == NULL) {
        config = &ROT_CTRL_CONFIG();
    }

    __ctrl_init(&self->base, CTRL_TYPE_ROT, self, __rot_update, &config->base);

    if (self->base.prop != NULL) {
        if (self->base.prop->datatype != DATATYPE_INT8) {
            ctrl_warn("rot_ctrl prop datatype is not INT8, setting to INT8");
            self->base.prop->datatype = DATATYPE_INT8;
        }
    }
    
    self->last_change = 0;
    self->a = a;
    self->b = b;
    self->debounce = config->debounce;
    
    io_pin_config_in(self->a, IO_PIN_FUNC_GPIO, IO_PULL_UP, false);
    io_pin_config_in(self->b, IO_PIN_FUNC_GPIO, IO_PULL_UP, false);
    // self->dir = self->a->value.get(self->a);

    if (self->base.prop != NULL) {
        if (self->base.prop->datatype != DATATYPE_INT8) {
            ctrl_warn("rot_ctrl prop datatype is not INT8, setting to INT8");
            self->base.prop->datatype = DATATYPE_INT8;
            prop_set_int8(self->base.prop, 0);
        }
    }

    btn_init(&self->sw, sw, &config->sw_config);
    event_init(&self->on_rotate);

    if (config->base.use_irq) {
        __ctrl_reg_irq(&self->base, a->pin_num, __rot_changed_irq_handler, GPIO_EDGE_FALL);
    }

    return self;
}

void rot_dispose(rot_ctrl_t *self) {
    // TODO: release claims?
    if (self != NULL) {
        __ctrl_unreg_irq(&self->base, self->a->pin_num);
    }
}




//**** JOYSTICK ****//
vector2_t joy2_get_value(joy2_ctrl_t *self) {
    vector2_t values = (vector2_t){ 
        .x = self->x.get_value.invoke(&self->x),
        .y = self->y.get_value.invoke(&self->y)
    };

    if (self->axis == JOY2_AXIS_FLIP_X) {
        values.x = 1.0f - values.x;
    } else if (self->axis == JOY2_AXIS_FLIP_Y) {
        values.y = 1.0f - values.y;
    } else if (self->axis == JOY2_AXIS_FLIP_XY) {
        values.x = 1.0f - values.x;
        values.y = 1.0f - values.y;
    } else if (self->axis == JOY2_AXIS_ROTATE_90) {
        float tmp = values.x;
        values.x = values.y;
        values.y = tmp;
    } else if (self->axis == JOY2_AXIS_ROTATE_180) {
        values.x = 1.0f - values.x;
        values.y = 1.0f - values.y;
    } else if (self->axis == JOY2_AXIS_ROTATE_270) {
        float tmp = values.x;
        values.x = values.y;
        values.y = 1.0f - tmp;
    }

    return values;
}

static void __joy2_update(ctrl_t *ctrl) {
    joy2_ctrl_t *self = ctrl->impl;
    
    vector2_t value = joy2_get_value(self);
    if (ctrl->prop != NULL) {
        prop_set_value(ctrl->prop, &value, sizeof(value));
    }
}

code_t joy2_init(joy2_ctrl_t *self, input_adc_t *x, input_adc_t *y, joy2_config_t *config) {
    if (config == NULL) {
        config = &JOY2_CTRL_CONFIG();
    }
    
    self->axis = config->axis;
    self->btn = NULL;
    
    // TODO: compound controls like this, made up of other controls, make the assumption
    // that the sub-controls are already initialized, which also means they will be registered
    // with the ctrl_mgr BEFORE the parent control. so by the time the parent control is
    // updated, the sub-controls have already been updated. if this breaks down for some reason,,
    // we may need some awareness of parent/child relationships in the ctrl_mgr to ensure
    // update order and such. for now, this is a simple assumption and should work.

    pot_init(&self->x, x, &config->x);
    pot_init(&self->y, y, &config->y);
    
    // btn is optional, and can be passed in as a pin or as an already initialized btn_ctrl_t
    // if the pin is passed in, we will create a new btn_ctrl_t instance
    // if the btn_ctrl_t is passed in, we will use that instance and not create a new one
    if (config->btn_inst != NULL) {
        self->btn = config->btn_inst;
        if (!__is_ctrl_registered(&self->btn->base)) {
            if (config->btn_pin != NULL) {
                btn_init(self->btn, config->btn_pin, &config->btn);
            } else {
                if (self->btn->input != NULL) {
                    btn_init(self->btn, self->btn->input, &config->btn);
                } else {
                    return ctrl_error(CODE_NOT_FOUND, "btn_inst is not registered and no pin provided");
                }
            }
        }
    } else if (config->btn_pin != NULL) {
        self->btn = mem->alloc(sizeof(btn_ctrl_t));
        if (self->btn == NULL) {
            return ctrl_error(CODE_ALLOC_FAIL, "failed to alloc btn_ctrl_t");
        }
        btn_init(self->btn, config->btn_pin, &config->btn);
    }
    
    __ctrl_init(&self->base, CTRL_TYPE_JOY2, self, __joy2_update, &config->base);

    self->get_value.owner = self;
    self->get_value.invoke = joy2_get_value;

    return CODE_SUCCESS;
}

void joy2_dispose(joy2_ctrl_t *self);

#endif
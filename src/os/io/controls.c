
#include "t3/io/irq.h"
#include "t3/io/controls.h"
#include "t3/core/log.h"


#if OS_CAPS_AND(IO_GPIO, IO_CONTROLS)


#define ROT_DEBOUNCE_RATE_MS 100.0
#define BTN_DEBOUNCE_RATE_MS 100.0

#define CTRL_IRQ_ALL_EVENTS GPIO_LEVEL_HIGH | GPIO_LEVEL_LOW | GPIO_EDGE_RISE | GPIO_EDGE_FALL


ctrl_mgr_t ctrl_mgr;
static ctrl_id_t __next_id = 0;

void ctrl_mgr_init(board_t *board, ctrl_mgr_config_t *config) {
    if (config == NULL) {
        ctrl_mgr_config_t tmp = CTRL_MGR_CONFIG_DEFAULT();
        config = &tmp;
    }
    
    ctrl_mgr.ctrls = NULL;
    ctrl_mgr.nctrls = 0;
    ctrl_mgr.nirq_reg = 0;
    ctrl_mgr.irq_enabled = config->enable_irq;
    if (config->enable_irq) {
        ctrl_mgr.irq_reg = mem->alloc(sizeof(ctrl_irq_reg_t) * board->io_pin_cnt);
    } else {
        ctrl_mgr.irq_reg = NULL;
    }
    ctrl_mgr.clock = config->clock;
    if (ctrl_mgr.clock == NULL) {
        ctrl_mgr.clock = stopwatch_create(TIME_PREC_S, true);
    }
}

void ctrl_mgr_update() {
    for (uint8_t i = 0; i < ctrl_mgr.nctrls; i++) {
        if (ctrl_mgr.ctrls[i]->update != NULL) {
            ctrl_mgr.ctrls[i]->update(ctrl_mgr.ctrls[i], ctrl_mgr.clock);
        }
    }
}

void __ctrl_reg(ctrl_t *ctrl) {
    ctrl->id = __next_id++; // TODO: could we use __next_id as the count of controls too? what if ctrls get disposed?
    ctrl_mgr.ctrls = mem->realloc(ctrl_mgr.ctrls, sizeof(ctrl_t*) * (ctrl_mgr.nctrls + 1));

    // if (ctrl_mgr.ctrls == NULL) {
    //     ctrl_mgr.ctrls = mem->alloc(sizeof(ctrl_t*));
    // } else {
    // }

    if (ctrl_mgr.ctrls != NULL) {
        ctrl_mgr.ctrls[ctrl_mgr.nctrls] = ctrl;
        ctrl_mgr.nctrls++;
    }
}

#if OS_CAPS(IO_IRQ)

// void __ctrl_irq_handler(pin_number_t gpio, io_event_t mask) {
//     if (ctrl_mgr.irq_enabled && ctrl_mgr.irq_reg != NULL) {
//         ctrl_irq_reg_t *reg = &ctrl_mgr.irq_reg[gpio];
//         if (reg->ctrl != NULL && reg->callback != NULL && (mask & reg->event_mask) > 0) {
//             ctrl_mgr.irq_reg[gpio].callback(ctrl_mgr.irq_reg[gpio].ctrl, mask);
//         } else {
//             error(CODE_IRQ_ERROR, "ctrl_irq[%i] triggered without proper reg", gpio);
//         }
//     } else {
//         error(CODE_IRQ_ERROR, "ctrl_irq triggered while irq disabled");
//         // TODO: unreg irq? assume it's a leak?
//     }
// }

void __gpio_irq_handler(event_t *event, void *sender, void *args, void *state) {
    if (ctrl_mgr.irq_enabled && ctrl_mgr.irq_reg != NULL) {
        gpio_irq_event_args_t *irq_args = args;
        irq_t *irq = (irq_t*)sender;
        io_pin_t *pin = irq_args->pin;
        ctrl_irq_reg_t *reg = &ctrl_mgr.irq_reg[pin->pin_num];
        if (reg->ctrl != NULL && reg->callback != NULL && (irq_args->event_mask & reg->event_mask) > 0) {
            ctrl_mgr.irq_reg[pin->pin_num].callback(ctrl_mgr.irq_reg[pin->pin_num].ctrl, irq_args->event_mask);
        } else {
            error(CODE_IRQ_ERROR, "ctrl_irq[%i] triggered without proper reg", pin->pin_num);
        }
    } else {
        error(CODE_IRQ_ERROR, "ctrl_irq triggered while irq disabled");
        // TODO: unreg irq? assume it's a leak?
    }
}

code_t __ctrl_reg_irq(ctrl_t *ctrl, pin_number_t pin_num, ctrl_irq_callbak_d callback, io_event_t event_mask) {
    if (ctrl_mgr.irq_enabled && ctrl_mgr.irq_reg != NULL) {
        // TODO: pass overwrite flag into function?
        if (ctrl_mgr.irq_reg[pin_num].ctrl != NULL) {
            warn("overwriting existing ctrl_irq[%i]", pin_num);
        }
        irq_t *irq = board_get_gpio_irq(BOARD_LOCAL, pin_num);

        if (irq == NULL) {
            return error(CODE_NOT_FOUND, "gpio[%i] does not have irq", pin_num);
        }
                
        ctrl_mgr.irq_reg[pin_num].ctrl = ctrl;
        ctrl_mgr.irq_reg[pin_num].callback = callback;
        ctrl_mgr.irq_reg[pin_num].event_mask = event_mask;

        event_manager_subscribe(&irq->events, &IRQ_EVENT_TRIGGERED, &__gpio_irq_handler, NULL);
        irq_enable(irq);

        // if (ctrl_mgr.nirq_reg == 0) {
        //     io_irq_configure(pin_num, event_mask, true, &__ctrl_irq_handler);
        // } else {
        //     io_irq_set_enabled(pin_num, event_mask, true);
        // }
        ctrl_mgr.nirq_reg++;

        return CODE_SUCCESS;
    } else {
        return error(CODE_IRQ_ERROR, "attempt to register irq[%i] event while ctrl_irq disabled", pin_num);
    }
}

code_t __ctrl_unreg_irq(ctrl_t *ctrl, pin_number_t pin_num) {
    if (ctrl_mgr.irq_enabled && ctrl_mgr.irq_reg != NULL) {
        if (ctrl_mgr.irq_reg[pin_num].ctrl != NULL && ctrl_mgr.irq_reg[pin_num].ctrl->id == ctrl->id) {
            ctrl_mgr.irq_reg[pin_num].ctrl = NULL;
            ctrl_mgr.irq_reg[pin_num].callback = NULL;
            ctrl_mgr.nirq_reg--;

            if (ctrl_mgr.nirq_reg == 0) {
                io_irq_configure(pin_num, CTRL_IRQ_ALL_EVENTS, false, NULL);
            } else {
                io_irq_set_enabled(pin_num, CTRL_IRQ_ALL_EVENTS, false);
            }

            return CODE_SUCCESS;
        } else {
            return error(CODE_NOT_FOUND, "ctrl_irq[%i] not registered to ctrl[%i]", pin_num, ctrl->id);
        }
    } else {
        return error(CODE_IRQ_ERROR, "attempt to register irq[%i] event while ctrl_irq disabled", pin_num);
    }
}

#endif


//**** BUTTON ****//
bool __btn_get_pressed(void *owner) {
    btn_ctrl_t *self = owner;
    return self->input->is_active.get(self->input);
}

code_t __btn_press_irq_handler(ctrl_t *ctrl, uint32_t mask) {
    code_t result = CODE_SUCCESS;
    if (ctrl != NULL) {
        if (ctrl->type == CTRL_TYPE_BTN) {
            btn_ctrl_t *btn = ctrl->impl;
            bool high = (mask & GPIO_EDGE_RISE) == GPIO_EDGE_RISE;
            if (ctrl->prop != NULL) {
                bool value = __btn_get_pressed(btn);
                prop_set_value(ctrl->prop, &value, sizeof(value));
            }
            if (btn->input->active_high == high) {
                event_emit(&btn->on_pressed, btn, NULL);
            } else {
                event_emit(&btn->on_released, btn, NULL);
            }
        } else {
            result = error(CODE_INVALID_TYPE, "btn_press expected btn_ctrl_t but got %i", ctrl->type);
        }
    } else {
        result = error(CODE_NOT_FOUND, "btn_press but no ctrl registered");
    }
    return result;
}

void __btn_update(ctrl_t *ctrl, stopwatch_t *clock) {
    btn_ctrl_t *self = ctrl->impl;

    time_base_t elapsed = time_convert(stopwatch_ticks_elapsed(clock, self->last_change), TIME_PREC_TICKS, TIME_PREC_MS);

    if (elapsed > BTN_DEBOUNCE_RATE_MS) {
        self->is_held = self->is_pressed.invoke(self);
        if (ctrl->prop != NULL) {
            bool value = __btn_get_pressed(self);
            prop_set_value(ctrl->prop, &value, sizeof(value));
        }
        if (!self->was_held && self->is_held) {
            event_emit(&self->on_pressed, self, NULL);
            self->last_change = clock->ticks;
        } else if (self->was_held && !self->is_held) {
            event_emit(&self->on_released, self, NULL);
            self->last_change = clock->ticks;
        }
        self->was_held = self->is_held;
    }
}

btn_ctrl_t *btn_init(btn_ctrl_t *self, io_pin_t *pin, btn_ctrl_config_t *config) {
    if (config == NULL) {
        btn_ctrl_config_t tmp = BTN_CTRL_CONFIG_DEFAULT();
        config = &tmp;
    }

    self->base.impl = self;
    self->base.type = CTRL_TYPE_BTN;
    self->base.update = &__btn_update;
    self->base.prop = config->prop;
    self->was_held = false;
    self->is_held = false;
    self->last_change = 0;
    __ctrl_reg(&self->base);
    self->input = pin;
    self->is_pressed.owner = self;
    self->is_pressed.invoke = &__btn_get_pressed;

    bool active_high = self->input->active_high;
    if (config->active_high.has_value) {
        active_high = config->active_high.value;
    }
    io_pin_config_in(self->input, IO_PIN_FUNC_GPIO, IO_PULL_UP, active_high);

    event_init(&self->on_pressed);
    event_init(&self->on_released);

    if (self->base.prop != NULL) {
        if (self->base.prop->datatype != DATATYPE_BOOL) {
            warn("btn_ctrl prop datatype is not BOOL, setting to BOOL");
            self->base.prop->datatype = DATATYPE_BOOL;
        }
        bool value = __btn_get_pressed(self);
        prop_set_value(self->base.prop, &value, sizeof(value));
    }
    
    if (config->use_irq) {
        __ctrl_reg_irq(&self->base, pin->pin_num, __btn_press_irq_handler, GPIO_EDGE_RISE | GPIO_EDGE_FALL);
    }

    return self;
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
        return self->range.x + ((self->range.y - self->range.x) *  algf_calc(self->alg, input_adc_get_value(self->input)));    
    } else {
        return self->range.x + ((self->range.y - self->range.x) * input_adc_get_value(self->input));    
    }
}

static void __pot_update(ctrl_t *ctrl, stopwatch_t *clock) {
    pot_ctrl_t *self = ctrl->impl;
    if (ctrl->prop != NULL) {
        float value = pot_get_value(self);
        prop_set_value(ctrl->prop, &value, sizeof(float));
    }
}

pot_ctrl_t *pot_init(pot_ctrl_t *self, input_adc_t *input, pot_ctrl_config_t *config) {
    if (config == NULL) {
        pot_ctrl_config_t tmp = POT_CTRL_CONFIG_DEFAULT();
        config = &tmp;
    }
    self->base.prop = config->prop;
    self->input = input;
    self->alg = config->alg;
    self->range.x = config->range.x;
    self->range.y = config->range.y;
    self->base.update = __pot_update;
    self->get_value.owner = self;
    self->get_value.invoke = &pot_get_value;

    if (self->base.prop != NULL) {
        if (self->base.prop->datatype != DATATYPE_FLOAT32) {
            warn("pot_ctrl prop datatype is not FLOAT32, setting to FLOAT32");
            self->base.prop->datatype = DATATYPE_FLOAT32;
        }
        __pot_update(&self->base, ctrl_mgr.clock);
    }
    
    return self;
}



//**** 2-WAY SWITCH ****//
bool sw2_get_value(sw2_ctrl_t *self) {
    return self->input->value.get(self->input);
}

code_t __sw2_changed_irq_handler(ctrl_t *ctrl, uint32_t mask) {
}

sw2_ctrl_t *sw2_init(sw2_ctrl_t *self, io_pin_t *input, sw2_ctrl_config_t *config) {
    if (config == NULL) {
        sw2_ctrl_config_t tmp = SW2_CTRL_CONFIG_DEFAULT();
        config = &tmp;
    }
    self->input = input;
    self->base.prop = config->prop;
    self->get_value.owner = self;
    self->get_value.invoke = &sw2_get_value;

    __ctrl_reg(&self->base);

    if (self->base.prop != NULL) {
        if (self->base.prop->datatype != DATATYPE_BOOL) {
            warn("rot_ctrl prop datatype is not BOOL, setting to BOOL");
            self->base.prop->datatype = DATATYPE_BOOL;
        }
    }

    if (config->use_irq) {
        __ctrl_reg_irq(&self->base, input->pin_num, __sw2_changed_irq_handler, GPIO_EDGE_FALL);
    }

    return self;
}


//**** ROTARY ENCODER ****//
code_t __rot_changed_irq_handler(ctrl_t *ctrl, uint32_t mask) {
    // TODO: shouldn't this be able to simply call __rot_update?
    code_t result = CODE_SUCCESS;
    if (ctrl != NULL) {
        if (ctrl->type == CTRL_TYPE_ROT) {
            rot_ctrl_t *self = ctrl->impl;
            
            ticks_t now = get_ticks(); 
            ticks_t te = now - self->last_change; //stopwatch_ticks_elapsed(ctrl_mgr.clock, self->last_change);
            time_base_t elapsed = time_convert(te, TIME_PREC_TICKS, TIME_PREC_MS);
            // debug("irq: (%li - %li) ticks=%li, elapsed=%lfms", ctrl_mgr.clock->ticks, self->last_change, te, elapsed);
            
            if (elapsed > ROT_DEBOUNCE_RATE_MS) {
                self->last_change = now;
                int8_t dir = self->a->value.get(self->a) == self->b->value.get(self->b) ? -1 : 1;

                self->dir = dir;

                if (ctrl->prop != NULL) {
                    prop_set_value(ctrl->prop, &self->dir, sizeof(self->dir));
                }
                
                event_emit(&self->on_rotate, self, NULL);
            }
        } else {
            result = error(CODE_INVALID_TYPE, "rot_changed expected rot_ctrl_t but got %i", ctrl->type);
        }
    } else {
        result = error(CODE_NOT_FOUND, "rot_changed but no ctrl registered");
    }
    return result;
}

void __rot_update(ctrl_t *ctrl, stopwatch_t *clock) {
    rot_ctrl_t *self = ctrl->impl;
    time_base_t elapsed = time_convert(stopwatch_ticks_elapsed(clock, self->last_change), TIME_PREC_TICKS, TIME_PREC_MS);
    if (elapsed > ROT_DEBOUNCE_RATE_MS) {
        if (!self->a->value.get(self->a)) {
            self->dir = self->a->value.get(self->a) == self->b->value.get(self->b) ? -1 : 1;
            self->last_change = stopwatch_now(clock);
            if (ctrl->prop != NULL) {
                prop_set_value(ctrl->prop, &self->dir, sizeof(self->dir));
            }
            event_emit(&self->on_rotate, self, NULL);
        }
    }
}

rot_ctrl_t *rot_init(rot_ctrl_t *self, io_pin_t *a, io_pin_t *b, io_pin_t *sw, rot_ctrl_config_t *config) {
    if (config == NULL) {
        rot_ctrl_config_t tmp = ROT_CTRL_CONFIG_DEFAULT();
        config = &tmp;
    }
    self->base.prop = config->prop;

    if (self->base.prop != NULL) {
        if (self->base.prop->datatype != DATATYPE_INT8) {
            warn("rot_ctrl prop datatype is not INT8, setting to INT8");
            self->base.prop->datatype = DATATYPE_INT8;
        }
    }
    
    self->base.impl = self;
    self->base.type = CTRL_TYPE_ROT;
    self->base.update = &__rot_update;
    self->last_change = 0;
    self->a = a;
    self->b = b;
    
    io_pin_config_in(self->a, IO_PIN_FUNC_GPIO, IO_PULL_UP, true);
    io_pin_config_in(self->b, IO_PIN_FUNC_GPIO, IO_PULL_UP, true);
    // self->dir = self->a->value.get(self->a);

    __ctrl_reg(&self->base);
    btn_init(&self->sw, sw, &config->sw_config);
    event_init(&self->on_rotate);

    if (config->use_irq) {
        __ctrl_reg_irq(&self->base, a->pin_num, __rot_changed_irq_handler, GPIO_EDGE_FALL);
    }

    return self;
}

void rot_dispose(rot_ctrl_t *self) {
    if (self != NULL) {
        __ctrl_unreg_irq(&self->base, self->a->pin_num);
    }
}

#endif
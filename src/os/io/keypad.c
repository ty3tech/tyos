#include "t3/io/keypad.h"


#if OS_CAPS(IO_KEYPAD)

static void __keypad_reset_pressed_keys(keypad_t *self) {
    if (self->pressed_keys != NULL) {
        MEMSET(self->pressed_keys, 0, strnlen(self->pressed_keys, KEYPAD_MAX_PRESSED_KEYS) + 1);
    }
    // self->__last_press_event = 0;
    self->__pressed_keys_index = 0;
    // MEMSET(self->__key_state, 0, self->col_count * self->row_count * sizeof(bool));
}

static bool __keypad_debounce_check(keypad_t *self) {
    if (self->debounce_ticks <= 0) {
        return true; // no debounce, always return true
    }

    ticks_t now = hal_get_ticks();
    if (self->__last_press_event == 0 || now - self->__last_press_event >= self->debounce_ticks) {
        return true; // debounce passed, allow the key press
    }
    
    return false; // debounce not passed, ignore the key press
}

static ticks_t __keypad_check_idle(keypad_t *self) {
    ticks_t now = hal_get_ticks();
    if (self->__last_press_event > 0 && strnlen(self->pressed_keys, KEYPAD_MAX_PRESSED_KEYS) > 0) {
        if (now - self->__last_press_event > self->idle_reset_ticks) {
            __keypad_reset_pressed_keys(self);

    #if OS_CAPS(CORE_EVENTS)
        event_emit(&self->on_idle, self, NULL);
    #endif
        }
    }
    return now;
}

static code_t __keypad_limit_reached(keypad_t *self, char c) {
    if (self->limit_behavior == KEYPAD_LIMIT_BEHAVIOR_RESET) {
        __keypad_reset_pressed_keys(self);
        return CODE_UNHANDLED; // reset the pressed keys and return unhandled, so the key can be added
    } else if (self->limit_behavior == KEYPAD_LIMIT_BEHAVIOR_IGNORE) {
        return CODE_SUCCESS; // do nothing, just ignore the key press and swallow the action by returning success
    } else if (self->limit_behavior == KEYPAD_LIMIT_BEHAVIOR_TRUNCATE) {
        // TODO: implement truncating the pressed keys
        // this would mean that the oldest keys are removed from the pressed keys string
        // and the new key is added to the end of the string
        // we would need to track the current position of the pressed keys string rather than
        // simply using it's length, so we can remove the oldest keys
        self->__pressed_keys_index = 0;
        return CODE_UNHANDLED; // reset the pressed keys index and return unhandled, so the key can be added
        // return error(CODE_UNIMPLEMENTED, "__keypad_limit_reached: truncating pressed keys is not implemented yet");
    } else {
        return error(CODE_INVALID_VALUE, "__keypad_limit_reached: invalid limit behavior: %d", self->limit_behavior);
    }
}

static slen_t __keypad_get_pressed_keys_max_length(keypad_t *self) {
    if (self->pressed_keys == NULL) {
        return 0;
    } else if (self->code != NULL) {
        // if the code is set, the pressed keys len should be the length of the code
        return strnlen(self->code, KEYPAD_MAX_PRESSED_KEYS);
    } else {
        // otherwise, we default to the max pressed keys length
        return KEYPAD_MAX_PRESSED_KEYS;
    }
}

static code_t __keypad_add_key(keypad_t *self, slen_t pin_index) {
    if (pin_index > self->col_count * self->row_count - 1) {
        return error(CODE_INDEX_OUT_OF_RANGE, "__keypad_add_key: pin_index: %d is out of range for a keypad of %dx%d", pin_index, self->col_count, self->row_count);
    }

    self->__last_press_event = __keypad_check_idle(self);
    
    char c = self->keymap[pin_index];
    slen_t len = strlen((const char *)self->pressed_keys);
    slen_t max_len = __keypad_get_pressed_keys_max_length(self);

    if (self->__pressed_keys_index >= max_len) {
        // limit reached, handle it according to the configured behavior
        if (self->code != NULL) {
#if OS_CAPS(CORE_EVENTS)
            event_emit(&self->on_code_failed, self, self->pressed_keys);
            __keypad_reset_pressed_keys(self);
            return CODE_SUCCESS;
#endif
        }
        
        code_t limit_code = __keypad_limit_reached(self, c);
        if (limit_code != CODE_UNHANDLED) {
            return limit_code; // if the limit behavior is not reset, ignore or truncate, we return the code
        }
        // if the limit_code is CODE_UNHANDLED, we continue to add the key
    }
    
    self->pressed_keys[self->__pressed_keys_index++] = c;

    if (self->limit_behavior != KEYPAD_LIMIT_BEHAVIOR_TRUNCATE) {
        // if the limit behavior is not truncate, we always terminate the string
        self->pressed_keys[self->__pressed_keys_index] = '\0';
    }

#if OS_CAPS(CORE_EVENTS)
    bool trigger_keypress = true;
#endif

    if (self->code != NULL) {
        if (strncmp(self->pressed_keys, self->code, KEYPAD_MAX_PRESSED_KEYS) == 0) {
            // code entered successfully
#if OS_CAPS(CORE_EVENTS)
            if (self->trigger_keypress_on_code_entered) {
                // emit a key press event for the code entered
                event_emit(&self->on_key_press, self, self->code);
            }
            event_emit(&self->on_code_entered, self, self->code);
            trigger_keypress = false;
#endif

            __keypad_reset_pressed_keys(self);
        }
    }

#if OS_CAPS(CORE_EVENTS)
    // TODO: should we fire both of these events when the code is entered? or one or the other?
    if (trigger_keypress) {
        event_emit(&self->on_key_press, self, &c);
    }
#endif
    
    return CODE_SUCCESS;
}

static sindex_t __keypad_get_pin_index(keypad_t *self, io_pin_t *pin) {
    sindex_t index = INDEX_NOT_FOUND;

    // for (slen_t r = 0; r < self->row_count; r++) {
    //     for (slen_t c = 0; c < self->col_count; c++) {
    //         index = r * self->col_count + c;
    //         io_pin_t *pin = self->pins[r * self->col_count + c];
    //         if (self->pins[index] == pin) {
    //             return index;
    //         }
    //     }
    // }
    return INDEX_NOT_FOUND;
}

static void __on_keypad_pin_irq(event_args_t *eargs) {
    keypad_t *self = eargs->state;
    io_pin_t *pin = eargs->sender;
    sindex_t pin_index = __keypad_get_pin_index(self, pin);

    if (pin_index < 0) {
        error(CODE_INDEX_OUT_OF_RANGE, "__on_keypad_pin_irq: unable to determine pin_index");
    } else {
        __keypad_add_key(self, pin_index);
    }
}


code_t keypad_init_3_4(keypad_t *self, io_pin_t *col_pins[3], io_pin_t *row_pins[4], keypad_config_t *config) {
    return keypad_init(self, 3, 4, col_pins, row_pins, KEYPAD_KEYMAP_3x4, config);
}

code_t keypad_init_4_4(keypad_t *self, io_pin_t *col_pins[4], io_pin_t *row_pins[4], keypad_config_t *config) {
    return keypad_init(self, 4, 4, col_pins, row_pins, KEYPAD_KEYMAP_4x4, config);
}

code_t keypad_init(keypad_t *self, slen_t col_count, slen_t row_count, io_pin_t **col_pins, io_pin_t **row_pins, 
    char *keymap, keypad_config_t *config) {
    validate(self != NULL);
    validate(col_pins != NULL);
    validate(row_pins != NULL);
    validate(keymap != NULL);
    validate(col_count > 0 && row_count > 0);
    
    if (config == NULL) {
        config = &KEYPAD_CONFIG();
    }
    
    self->col_count = col_count;
    self->row_count = row_count;
    self->col_pins = col_pins;
    self->row_pins = row_pins;
    self->keymap = keymap;
    self->is_enabled = config->is_enabled;
    self->code = config->code;
    self->idle_reset_ticks = config->idle_reset_ticks;
    self->debounce_ticks = config->debounce_ticks > 0 ? config->debounce_ticks : KEYPAD_DEBOUNCE_TICKS_DEFAULT;
    self->limit_behavior = config->limit_behavior;
    self->pressed_keys = config->pressed_keys;
    self->trigger_keypress_on_code_entered = config->trigger_keypress_on_code_entered;
    self->__use_irq = config->use_irq;
    self->__key_state = config->key_state != NULL ? config->key_state : MALLOC0(sizeof(bool) * self->row_count * self->col_count);
#if OS_CAPS(CORE_LOG)
    self->log = config->log;
#endif
#if OS_CAPS(CORE_EVENTS)
    event_init(&self->on_key_press);    
    event_init(&self->on_idle);
    event_init(&self->on_code_entered);
#endif

    if (config->code != NULL) {
        keypad_set_code(self, config->code);
    } else {
        self->pressed_keys = MALLOC0(KEYPAD_MAX_PRESSED_KEYS + 1); // +1 for NULL terminator
    }

    // TODO: not sure how to make IRQ's work with the keypad, since we need to set the column pins to high
    // to read the state of the row pins, we could use a timer to set the column pins to high
    // and then read the state of the row pins, but that would be a bit inefficient
    // or a PIO program could be used, but that assumes the PIO is available
    if (config->use_irq) {
        for (slen_t r = 0; r < self->row_count; r++) {
            io_pin_t *pin = self->row_pins[r];
            try_fail(io_pin_irq_add_callback(pin, __on_keypad_pin_irq, self));
        }
    } else {
        // any setup? assuming here that the user must call keypad_update to update state
    }

    return CODE_SUCCESS;
}

void keypad_reset(keypad_t *self) {
    self->code = NULL;
    __keypad_reset_pressed_keys(self);
    self->__last_press_event = 0;
}

void keypad_set_enabled(keypad_t *self, bool enabled) {
    if (enabled != self->is_enabled) {
        self->is_enabled = enabled;
        // reset the pressed keys state whenever we change the enabled state
        __keypad_reset_pressed_keys(self);
    }
}

// updates the keypad state, only needs to be called if the keypad is not using IRQs
code_t keypad_update(keypad_t *self) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(self->col_pins != NULL, CODE_NULL_REF);
    validatec(self->row_pins != NULL, CODE_NULL_REF);
    validatec(self->keymap != NULL, CODE_NULL_REF);

    if (!self->is_enabled) {
        return CODE_NO_CHANGE; // if the keypad is not enabled, we do not update it
    }

    if (!__keypad_debounce_check(self)) {
        // debounce not passed, ignore the key press
        return CODE_NO_CHANGE;
    }

    __keypad_check_idle(self);
    
    for (slen_t c = 0; c < self->col_count; c++) {
        io_pin_t *col_pin = self->col_pins[c];
        // set the column pin to high to read the state of the row pins
        col_pin->value.set(col_pin, true);
        
        for (slen_t r = 0; r < self->row_count; r++) {
            slen_t pin_index = (r * self->col_count) + c;
            io_pin_t *row_pin = self->row_pins[r];
            bool is_pressed = row_pin->value.get(row_pin);
            bool was_pressed = self->__key_state[pin_index];
            self->__key_state[pin_index] = is_pressed;

            if (was_pressed == false && is_pressed == true) {
                __keypad_add_key(self, pin_index);
            }
        }

        col_pin->value.set(col_pin, false); // set the column pin back to low
    }

    return CODE_SUCCESS;
}

// returns all currently pressed keys, or NULL if no keys are pressed
// will call keypad_update first if IRQs are not enabled
char *keypad_read(keypad_t *self) {
    if (!self->is_enabled) {
        return NULL;
    }

    if (!self->__use_irq) {
        keypad_update(self);
    }
    return self->pressed_keys;
}

code_t keypad_set_code(keypad_t *self, char *code) {
    keypad_reset(self);
    self->code = code;

    if (self->code == NULL && (self->pressed_keys == NULL || strnlen(self->pressed_keys, KEYPAD_MAX_PRESSED_KEYS) < KEYPAD_MAX_PRESSED_KEYS)) {
        // if no code is set and no keys are pressed, we can just return
        self->pressed_keys = MALLOC0(KEYPAD_MAX_PRESSED_KEYS + 1); // +1 for NULL terminator
    } else if (self->pressed_keys == NULL || strnlen(self->pressed_keys, KEYPAD_MAX_PRESSED_KEYS) != strnlen(code, KEYPAD_MAX_PRESSED_KEYS)) {
        // if the pressed keys buffer is not large enough, reallocate it
        if (self->pressed_keys != NULL) {
            TRY_FREE(self->pressed_keys);
        }
        self->pressed_keys = MALLOC0(strnlen(code, KEYPAD_MAX_PRESSED_KEYS) + 1); // +1 for NULL terminator
    }

    return CODE_SUCCESS;
}

void keypad_dispose(keypad_t *self) {
#if OS_CAPS(CORE_EVENTS)
    event_dispose(&self->on_key_press);
    event_dispose(&self->on_idle);
    event_dispose(&self->on_code_entered);
#endif
#if OS_CAPS(CORE_LOG)
    if (self->log != NULL) {
        TRY_FREE(self->log);
    }
#endif
    if (self->pressed_keys != NULL) {
        TRY_FREE(self->pressed_keys);
    }
    if (self->__key_state != NULL) {
        TRY_FREE(self->__key_state);
    }

    if (self->__use_irq) {
        if (self->row_pins != NULL) {
            for (slen_t r = 0; r < self->row_count; r++) {
                io_pin_t *pin = self->row_pins[r];
                if (pin != NULL) {
                    // we don't know, (unless we decide to track it) if the pin was initialized with IRQs or not
                    // so we will just remove the callback if it exists
                    io_pin_irq_remove_callback(pin, __on_keypad_pin_irq);
                }
            }
        }
    }
}

#endif
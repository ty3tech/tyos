#pragma once


#include "t3/core.h"
#include "t3/core/events.h"
#include "t3/core/log.h"
#include "t3/io/pins.h"


#if OS_CAPS(IO_KEYPAD)


/*
    the keypad is a matrix of buttons, where each button is connected to a row and a column pin.
    the column pins are are sent a signal (high or low) to test for a pressed button.
    when a button is pressed, the row pin will read the signal from the column pin, and the
    button will be registered as pressed based on the column/row combination. 
    the keymap is a 2D array of characters that maps the row and column pins to characters.
    these are a simple and common module for embedded systems, and are often used as a numeric keypad
    or simple access control system.
*/

#ifndef KEYPAD_MAX_PRESSED_KEYS
// the maximum number of keys that can be pressed at once, this is used to allocate memory for the pressed_keys string
// this is a soft limit, meaning that the keypad can still function with more keys pressed,
// but the pressed_keys string will be truncated to this length.
#define KEYPAD_MAX_PRESSED_KEYS 64
#endif
#define KEYPAD_KEYMAP_3x4 "123456789*0#"
#define KEYPAD_KEYMAP_4x4 "123A456B789C*0#D"
// TODO: this needs to be dependent on the precision of 'ticks' on the current platform
// i.e. if ticks is in microseconds, this value will be different than if ticks is in milliseconds
#define KEYPAD_TIMEOUT_TICKS_DEFAULT 2000000
#define KEYPAD_DEBOUNCE_TICKS_DEFAULT 20000

typedef enum {
    KEYPAD_LIMIT_BEHAVIOR_RESET, // reset the pressed keys when the limit is reached
    KEYPAD_LIMIT_BEHAVIOR_TRUNCATE, // truncate the pressed keys when the limit is reached (replace the oldest keys with new ones)
    KEYPAD_LIMIT_BEHAVIOR_IGNORE, // ignore the pressed keys when the limit is reached
} keypad_limit_behavior_t;

typedef struct {
    slen_t col_count;
    slen_t row_count;
    // array of column pins, must match the col_count of the keypad.
    io_pin_t **col_pins;
    // array of row pins, must match the row_count of the keypad.
    io_pin_t **row_pins;
    // 2D array of characters, size is row_count * col_count
    // these keys are used to map the pins to characters, and the order of the keys
    // is row-major, meaning the first row is the first set of keys, followed by the second row, and so on.
    const char *keymap;
    // the string is a null-terminated string of currently pressed keys, or NULL if no keys are pressed
    // the order of the keys is chronological, meaning the first key pressed is the first key in the string
    // NOTE: this field is only automically updated if the keypad is using IRQs
    // otherwise, it must be updated manually by calling keypad_update(), or keypad_read()
    char *pressed_keys;
    // a optional code, or series of keys, that the numpad will listen for and emit
    // an event when the sequence is pressed within the configured time window
    char *code;
    // the time in ticks after the numpad has gone idle (not receiving any key press)
    // before the numpad will reset it's current input string. this determines when a 
    // user begins and ends typing the current code, if specified.
    ticks_t idle_reset_ticks;
    ticks_t debounce_ticks; // the time in ticks to debounce the key presses, to avoid false positives
    keypad_limit_behavior_t limit_behavior; // the behavior when the pressed keys limit is reached
    bool is_enabled; // whether the keypad is enabled or not, if false, the keypad will not respond to key presses
    bool *__key_state;
    bool __use_irq;
    ticks_t __last_press_event;
    slen_t __pressed_keys_index; // the current index in the pressed_keys string, used for truncating the string
    COMPONENT_LOG_OPT
#if OS_CAPS(CORE_EVENTS)
    bool trigger_keypress_on_code_entered; // whether to trigger a key press event when the code is entered
    event_t on_key_press;
    event_t on_idle;
    event_t on_code_entered;
    event_t on_code_failed; // optional event that is emitted when the code is not entered correctly
#endif
} keypad_t;

typedef struct {
    char *code; // the code to set
    ticks_t idle_reset_ticks; // the time in ticks after which the code will be reset
    // optional array of chars that will hold the currently pressed keys. if provided, 
    // the length must be sufficient to hold number of keys in any code set on the keypad,
    // plus a NULL terminator char. if omitted, the keypad will allocate this automatically.
    char *pressed_keys;
    // optional array of bools that will hold the state of each key in the keypad.
    // if provided, the length must be sufficient to hold number of keys in the keypad.
    // if omitted, the keypad will allocate this automatically.
    bool *key_state;
    // whether to use IRQs for the keypad, if true, the keypad will automatically update
    // the pressed_keys and key_state fields when a key is pressed or released.
    // if false, the keypad must be updated manually by calling keypad_update() or keypad_read().
    // this is useful for low-power applications where the keypad is not used frequently,
    bool use_irq;
    bool is_enabled;
    bool trigger_keypress_on_code_entered; // whether to trigger a key press event when the code is entered
    ticks_t debounce_ticks; // the time in ticks to debounce the key presses, to avoid false positives
    keypad_limit_behavior_t limit_behavior;
    COMPONENT_LOG_OPT_CONFIG
} keypad_config_t;
#define KEYPAD_CONFIG_DEFAULT \
    .code = NULL, \
    .idle_reset_ticks = KEYPAD_TIMEOUT_TICKS_DEFAULT, \
    .use_irq = false, \
    .is_enabled = true, \
    .limit_behavior = KEYPAD_LIMIT_BEHAVIOR_RESET, \
    .pressed_keys = NULL, \
    .key_state = NULL, \
    .trigger_keypress_on_code_entered = true, \
    .debounce_ticks = KEYPAD_DEBOUNCE_TICKS_DEFAULT, \
    COMPONENT_LOG_OPT_CONFIG_DEFAULT
#define KEYPAD_CONFIG(...) CONFIG(keypad_config_t, KEYPAD_CONFIG_DEFAULT OPT_VARGS(__VA_ARGS__))


code_t keypad_init_3_4(keypad_t *self, io_pin_t *col_pins[3], io_pin_t *row_pins[4], keypad_config_t *config);
code_t keypad_init_4_4(keypad_t *self, io_pin_t *col_pins[4], io_pin_t *row_pins[4], keypad_config_t *config);
code_t keypad_init(keypad_t *self, slen_t col_count, slen_t row_count, io_pin_t **col_pins, io_pin_t **row_pins, char *keymap, keypad_config_t *config);
// updates the keypad state, only needs to be called if the keypad is not using IRQs
code_t keypad_update(keypad_t *self);
// returns all currently pressed keys, or NULL if no keys are pressed
char *keypad_read(keypad_t *self);
code_t keypad_set_code(keypad_t *self, char *code);
void keypad_set_enabled(keypad_t *self, bool enabled);
void keypad_reset(keypad_t *self);
void keypad_dispose(keypad_t *self);

#endif
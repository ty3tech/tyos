#include "t3/modules/blink/module.h"
#include "t3/time.h"
#include "t3/log.h"
#include "t3/io/board.h"


blinky_t mod_inst;

void module_run(module_t *mod) {
    blinky_t *blink = mod->impl;
    mod->state = MOD_STATE_RUNNING;

    bool is_on = false;

    debug("entering main loop");

    while (mod->state == MOD_STATE_RUNNING)
    {
        sleep(500, TIME_PREC_MS);

        io_pin_set_value(blink->blink_pin, is_on);

        is_on = !is_on;

        debug("is_on=%i", is_on);
    }

    mod->state = MOD_STATE_HALTED;
}

void module_halt(module_t *mod) {

}

void module_init(module_t *mod) {

}

module_t *module_load(board_t *board) {
    mod_inst.base.impl = &mod_inst;
    mod_inst.base.board = board;
    mod_inst.blink_pin = board_get_pin(board, 12);
    mod_inst.base.init = &module_init;
    mod_inst.base.start = &module_run;
    mod_inst.base.stop = &module_halt;

    return &mod_inst.base;
}
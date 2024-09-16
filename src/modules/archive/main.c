#include "gtr_pal.h"
#include <stdio.h>
#include <setjmp.h>
#include "pico/sem.h"
#include "t3/snx4595.h"

// #define PICO_USE_MALLOC_MUTEX 1

bool is_running = true;
int core1_retval = 0;
int core0_retval = 0;

binary_hell_t app;
ctrl_mgr_t ctrl_mgr;

int __exit(int exit_code) {
    is_running = false;

    printf("returning with exit code: %i", exit_code);

    if (exit_code != 0) {
        printf("EXIT WITH NON-ZERO ERROR CODE: %i", exit_code);
    }

    sleep_ms(10);

    return exit_code;
}

void init_audio_player(binary_hell_t *app, playback_source_t *source) {
    if (app->player.base.source == NULL) {
        debug("creating sn76489_player...");
        sn76489_player_init(&app->player, &app->synth, source, &app->clock);
        rhythm_change(&app->player.base.rhythm, 120, 4, 4);
    } else {
        debug("changing sn76489_player source...");
        audio_player_change_source(&app->player.base, source);
    }
}

void gtr_pal_board_init(gtr_pal_board_t *self) {
}



int main() {
    stdio_init_all();

    async_reset();

    stopwatch_init(&app.clock, TIME_PREC_US, true);

    log_init(true, &app.clock, NULL);
    
    debug("gtr_pal initializing...");

    jmp_buf __core0_err_handler;
    core0_retval = set_error_handler(&__core0_err_handler);
    if (core0_retval != 0) {
        goto exit;
    }

    debug("initializing pico board");
    pico_board_init(&app.board.base);

    debug("initializing components");
    debug("initializing ctrl_mgr");
    ctrl_mgr_init(&app.board.base.base, &app.clock, true);
    // led_init(&app.board.led_red, &app.board.base.gp22, true);
    led_init(&app.board.led_yellow, &app.board.base.gp21, false);
    debug("initializing rot1");
    rot_init(&app.board.rot1, &app.board.base.gp10, &app.board.base.gp11, &app.board.base.gp13, true);

    mcp3200_init(&app.adc2, MCP3202, &app.board.base.gp2, &app.board.base.gp3, &app.board.base.gp4, 
        &app.board.base.gp5, mcp3200_get_max_baud_rate(3.3));
    // app.pot1 = mcp3200_get_pin(&app.adc2, 1);
    // app.pot2 = input_adc_create(1);
    // app.pot3 = input_adc_create(2);

    algf_t *alg = algf_create(log7f, 0);

    pot_init(&app.board.pot1, mcp3200_get_pin(&app.adc2, 1), 0, 1, alg);
    pot_init(&app.board.pot2, input_adc_create(1), .0, .25, alg);
    pot_init(&app.board.pot3, input_adc_create(1), .0, 1, NULL);

    snx4595_t *shift_reg = snx4595_create(&app.board.base.gp6, 
        &app.board.base.gp7, &app.board.base.gp8, NULL, NULL, 1);
    
    // debug("creating shift_reg2");
    // snx4595_t *shift_reg2 = snx4595_create(&app.board.base.gp14, 
    //     &app.board.base.gp15, &app.board.base.gp12, NULL, NULL, 1);
    // shift_reg2->bit_order = BIT_ORDER_MSB;
    // debug("initializing lcd");
    // lcd_init_4pin(&app.board.lcd, 
    //     &app.board.base.gp9, //en
    //     NULL, //rw
    //     &app.board.base.gp12, //rs
    //     &app.board.base.gp14, //d4
    //     &app.board.base.gp15, //d5
    //     &app.board.base.gp27, //d6
    //     &app.board.base.gp28, //d7
    //     true); 
    // lcd_init_4pin(&app.board.lcd, 
    //     &app.board.base.gp9,
    //     // snx4595_get_pin(shift_reg2, 0, true), //en
    //     NULL, //rw
    //     // &app.board.base.gp22,
    //     snx4595_get_pin(shift_reg2, 0, true), //rs
    //     snx4595_get_pin(shift_reg2, 2, true), //d4
    //     snx4595_get_pin(shift_reg2, 3, true), //d5
    //     snx4595_get_pin(shift_reg2, 4, true), //d6
    //     snx4595_get_pin(shift_reg2, 5, true),
    //     true); //d7
    
    menu_init(&app);
    
    // sn76489_init(&app.synth, 14, 1600000, 15, 13, 12, shift_reg, NULL);
    sn76489_init(&app.synth, &app.board.base.gp17, 1600000, &app.board.base.gp16, 
        &app.board.base.gp18, &app.board.base.gp19, shift_reg, NULL);
    debug("created synth with tone range: %i - %i", app.synth.min_tone, app.synth.max_tone);
    
    sn76489_set_atten(&app.synth, 0, SN76489_ATTEN_MUTE);
    sn76489_set_atten(&app.synth, 1, SN76489_ATTEN_MUTE);
    sn76489_set_atten(&app.synth, 2, SN76489_ATTEN_MUTE);
    sn76489_set_atten(&app.synth, 3, SN76489_ATTEN_MUTE);
    
    debug("initializing music lib...");
    music_init(&app.meta.music);
    

    // generate_song(&app);
    play_guitar(&app);

exit:
    app.board.led_yellow.is_active.set(&app.board.led_yellow, false);
    // app.board.led_yellow.is_active.set(&app.board.led_red, false);

    return __exit(core0_retval);
}


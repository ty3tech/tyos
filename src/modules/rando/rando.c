#include "t3/plugins/rando/module.h"
#include "t3/audio/song.h"
#include "t3/io/controls.h"

music_generator_t song_gen;
snx4595_t shift_reg;

// float __pot1_ctrl(void *parent, float current, sound_t *sound) {
//     return input_adc_get_value(app_ref->pot1);
// }

// float __pot2_ctrl(void *parent, float current, sound_t *sound) {
//     return input_adc_get_value(app_ref->pot2);
// }

// float __pot3_ctrl(void *parent, float current, sound_t *sound) {
//     return input_adc_get_value(app_ref->pot3);
// }

void __init_audio_player(playback_source_t *source) {
    if (mod.player.base.source == NULL) {
        debug("creating sn76489_player...");
        sn76489_player_init(&mod.player, &mod.synth, source, &sys.clk);
        rhythm_change(&mod.player.base.rhythm, 180, 6, 4);
    } else {
        debug("changing sn76489_player source...");
        audio_player_change_source(&mod.player.base, source);
    }
}

void rando_init() {
    debug("creating song_generator...");
    music_init(&mod.meta.music);

    debug("creating snx4595...");
    snx4595_init(&shift_reg, 
        board_claim_pin(sys.board, 6), 
        board_claim_pin(sys.board, 7), 
        board_claim_pin(sys.board, 14), 
        NULL, NULL, 1);
    
    debug("creating sn76489...");
    sn76489_init(&mod.synth, 
        board_claim_pin(sys.board, 17), 
        1600000, 
        board_claim_pin(sys.board, 16), 
        board_claim_pin(sys.board, 18), 
        board_claim_pin(sys.board, 19), 
        &shift_reg, 
        NULL);
    debug("created synth with tone range: %i - %i", mod.synth.min_tone, mod.synth.max_tone);

    sn76489_mute(&mod.synth);

    // scale_generator_init(&song_gen, &app->meta.music, 1);
    song_generator_init(&song_gen, &mod.meta.music, 3);

    __init_audio_player(&song_gen.base);
    rhythm_change(&mod.player.base.rhythm, 120, 4, 4);
    // app->player.base.mixer.master.volume_ctrl = &__pot3_ctrl;

    ctrl_mgr_init(sys.board, false);

    // stopwatch_timer_t *timer = stopwatch_timer_create(&app->clock, "main_loop", 1, TIME_PREC_S, true);
    // debug("creating chorus plugin...");
    // chorus_plugin_t *chorus = chorus_create(.15, .3, 1);
    // chorus->speed_ctrl = &__pot2_ctrl;
    // chorus->depth_ctrl = &__pot3_ctrl;
    // playback_channel_insert_plugin(&app->player.base.mixer.master, &chorus->base, 0, false);

    // debug("creating envelope plugin...");
    // envelope_plugin_t *env = envelope_create(.01, .1, .3, .2);
    // env->attack_ctrl = &app->pot2.get_value;
    // env->decay_ctrl = &app->pot3.get_value;
    // playback_channel_insert_plugin(&app->player.base.mixer.master, &env->base, 0, true);

}

void rando_start() {
    // TODO: playback controls?
    // audio_player_start(&mod.player);
}

void rando_update() {
    ctrl_mgr_update(&sys.clk);
    sn76489_player_update(&mod.player);
}

void rando_stop() {

}


#include "gtr_pal.h"
#include "t3/effects.h"

music_generator_t song_gen;
binary_hell_t *app_ref = NULL;

// float __pot1_ctrl(void *parent, float current, sound_t *sound) {
//     return input_adc_get_value(app_ref->pot1);
// }

// float __pot2_ctrl(void *parent, float current, sound_t *sound) {
//     return input_adc_get_value(app_ref->pot2);
// }

// float __pot3_ctrl(void *parent, float current, sound_t *sound) {
//     return input_adc_get_value(app_ref->pot3);
// }


void generate_song(binary_hell_t *app) {
    app_ref = app;
    debug("creating song_generator...");
    // scale_generator_init(&song_gen, &app->meta.music, 1);
    song_generator_init(&song_gen, &app->meta.music, 3);

    init_audio_player(app, &song_gen.base);
    rhythm_change(&app->player.base.rhythm, 120, 4, 4);
    // app->player.base.mixer.master.volume_ctrl = &__pot3_ctrl;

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

    debug("starting main loop...");
    while (is_running) {
        stopwatch_update(&app->clock);
        ctrl_mgr_update();
        sn76489_player_update(&app->player);
        tight_loop_contents();

        // if (stopwatch_timer_has_elapsed(timer)) {
        //     debug("master volume: %f", app->player.base.mixer.master.volume);
        //     stopwatch_timer_reset(timer);
        // }
    }
}
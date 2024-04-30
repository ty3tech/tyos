#include "gtr_pal.h"

freq_mon_t *freq_mon = NULL;

void run_freq_mon() {
    freq_mon = freq_mon_begin_digital(16);

    __ready_async();
    __wait_async();
    
    while (is_running) {
        tight_loop_contents();
    }

    freq_mon_end(freq_mon);
    freq_mon = NULL;

    exit_async(RETVAL_NORMAL);
}

void freq_mon_loop() {
    bool was_idle = true;
    bool is_idle = true;
    double last_freq;
    double freq;
    int i;

    while (is_running) {
        if (sem_acquire_timeout_us(freq_mon->lock, 500)) {
            is_idle = freq_mon_is_idle(freq_mon);
            if (!is_idle) {
                // freq = _main_freq_mon->avg_freq;
                freq = freq_mon->freq;
            }
            sem_release(freq_mon->lock);

            if (!was_idle && is_idle) {
                printf("avg: %lf\n", freq_mon->avg_freq);
                // freq_mon_print(_main_freq_mon);
            }
            // if (freq != last_freq) {
            //     printf("CORE0: avg_freq: %lf\n", freq);
            // }
            last_freq = freq;
            was_idle = is_idle;

            if (is_idle) {
                sn76489_set_atten(synth, 0, SN76489_ATTEN_MUTE);
                sn76489_set_atten(synth, 1, SN76489_ATTEN_MUTE);
            } else if (last_freq >= synth->min_tone && last_freq <= synth->max_tone) {
                sn76489_set_tone(synth, 0, (uint16_t)freq);
                sn76489_set_atten(synth, 0, 8);

                // sn76489_set_tone(synth, 1, (uint16_t)freq_mon->raw_freq);
                // sn76489_set_atten(synth, 1, 8);
            }
        } else {
            // printf("main: failed to acquire freq_mon lock\n");
        }

        sleep_ms(1);
    }
}

void monitor_freq() {
    run_async("monitor_freq", run_freq_mon);

    freq_mon_loop();
}
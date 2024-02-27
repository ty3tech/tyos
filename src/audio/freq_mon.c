#include <stdio.h>
#include "pico/stdlib.h"
#include "t3/freq_mon.h"

static freq_mon_t current;

static double us_to_s(uint64_t us) {
    // printf("converting %li to seconds\n");
    return (double)us / (1000 * 1000);
}

static void freq_mon_reset(freq_mon_t *mon) {
    mon->was_idle = true;
    mon->init_count = 0;
    mon->total = 0;
    mon->avg_freq = 0;
    mon->freq = 0;
    mon->start = 0;
    mon->last = 0;
    mon->edge_count = 0;
    mon->print_elapsed = 0;
    // for (int i = 0; i < ROLLING_COUNT; i++) {
    //     mon->freqs[i] = 0;
    // }
    for (int i = 0; i < HARMONIC_COUNT; i++) {
        mon->duty_counts[i] = 0;
        mon->duty_values[i] = 0;
    }
}

static void freq_mon_update(freq_mon_t *mon, bool rising) {
    uint64_t now = time_us_64();
    double elapsed = us_to_s(now - mon->last);

    // printf("now=%li, last=%li, elapsed=%lf");

    if (mon->last > 0) {
        if (elapsed > IDLE_ELAPSED) {
            freq_mon_reset(mon);
            printf("resetting monitor...\n\n");
            return;
        }
    }
    
    mon->print_elapsed += elapsed;
    mon->last = now;

    if (mon->start == 0) {
        mon->start = now;
    } else {
        if (mon->init_count < FIRST_SAMPLES) {
            mon->init_count++;
        } else if (mon->init_count == FIRST_SAMPLES) {
            mon->start = now;
            mon->edge_count = 0;
            mon->init_count++;
        } else {
            mon->edge_count++;
            mon->freq = (double)mon->edge_count / us_to_s(now - mon->start);

            if (mon->freq == 0) {
                printf("ERROR: got 0 freq from %lf / %lf\n", (double)mon->edge_count, us_to_s(now - mon->start));
                return;
            }

            // if (mon->cur_val >= ROLLING_COUNT) {
            //     mon->total -= mon->freqs[mon->cur_val % ROLLING_COUNT];
            //     mon->avg_freq = (mon->total + mon->freq) / ROLLING_COUNT;
            // } else {
            //     mon->avg_freq = (mon->total + mon->freq) / (double)mon->cur_val;
            // }

            // mon->avg_freq = (mon->total + mon->freq) / (double)mon->cur_val;
            // mon->total += mon->avg_freq;
            // mon->freqs[mon->cur_val % ROLLING_COUNT] = mon->avg_freq;

            if (mon->edge_count > ROLLING_COUNT) {
                // look for harmonics using duty cycle
                double duty = mon->duty_values[0] / (double)mon->duty_counts[0];
                // printf("checking duty base %lf for freq %lf:\n", duty, mon->freq);
                // double spacing = duty * .25;
                // double low = duty - spacing;
                // double high = duty + spacing;
                double high = duty * 1.1;
                double low = duty * .9;

                for (int i = 0; i < HARMONIC_COUNT; i++) {
                    // double high = duty * 1.25;
                    // double low = duty * .75;

                    // printf("    checking duty %i: > %lf && < %lf\n", i, low, high);
                    if (mon->freq > low && mon->freq < high) {
                        mon->duty_counts[i]++;
                        // mon->duty_values[i] += mon->freq;
                        mon->duty_values[i] += (mon->duty_values[i] + mon->freq) / (double)mon->duty_counts[i];
                        return;
                    }
                    // low += spacing;
                    // high += spacing;
                    // duty += spacing;
                }

                // printf("ERROR: freq %lf did not fall into any duty cycle\n", mon->freq);
            } else {
                mon->avg_freq = (mon->total + mon->freq) / (double)mon->edge_count;
                mon->total += mon->avg_freq;
                mon->duty_counts[0]++;
                mon->duty_values[0] += mon->avg_freq;
            }
        }

        // if (mon->print_elapsed >= PRINT_FREQ) {
        //     freq_mon_print(mon);
        //     mon->print_elapsed = 0;
        // }
    }
}

static void on_edge_change(uint gpio, uint32_t event_mask) {
    // TODO: allow for multiple concurrent monitors on different pins?
    freq_mon_update(&current, event_mask & MONITOR_EDGE == MONITOR_EDGE);
}

freq_mon_t* freq_mon_begin(uint pin) {
    freq_mon_reset(&current);
    current.pin = pin;
    gpio_set_irq_enabled_with_callback(pin, MONITOR_EDGE, true, &on_edge_change);
    return &current;
}

void freq_mon_end(freq_mon_t *mon) {
    gpio_set_irq_enabled_with_callback(mon->pin, MONITOR_EDGE, false, NULL);
}

bool freq_mon_is_idle(freq_mon_t *mon) {
    return mon->start == 0 || us_to_s(time_us_64() - mon->last) > IDLE_ELAPSED;
}

void freq_mon_print(freq_mon_t *mon) {
    printf("FREQ=%lf, T/C=%lf/%i, elapsed=%lf\n", mon->avg_freq, mon->total, mon->edge_count, us_to_s(time_us_64() - mon->start));
    for (int i = 0; i < HARMONIC_COUNT; i++) {
        printf("    harmonic %i = %lf, T/C=%lf/%li\n", i, mon->duty_values[i] / (double)mon->duty_counts[i], mon->duty_values[i], mon->duty_counts[i]);
    }
}
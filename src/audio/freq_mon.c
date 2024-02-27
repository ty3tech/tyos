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
    mon->skip_count = 0;
    // for (int i = 0; i < ROLLING_COUNT; i++) {
    //     mon->freqs[i] = 0;
    // }
    for (int i = 0; i < HARMONIC_COUNT; i++) {
        mon->harm_counts[i] = 0;
        mon->harm_values[i] = 0;
        mon->harm_widths[i] = 0;
    }
}

static void freq_mon_update(freq_mon_t *mon, bool rising, bool falling) {
    uint64_t now = time_us_64();
    double elapsed = us_to_s(now - mon->last);

    if (mon->last > 0) {
        if (elapsed > IDLE_ELAPSED) {
            freq_mon_reset(mon);
            printf("resetting monitor...\n\n");
            return;
        }
    }

    if (elapsed == 0) {
        printf("ERROR: got 0 elapsed event.");
        return;
    }
    
    if (rising && falling) {
        mon->skip_count++;
        return;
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
            mon->avg_freq = (mon->total + mon->freq) / (double)mon->edge_count;
            mon->total += mon->avg_freq;

            if (mon->freq == 0) {
                printf("ERROR: got 0 freq from %lf / %lf\n", (double)mon->edge_count, us_to_s(now - mon->start));
                return;
            }

            // Measure pulse width. Rising edge indicates the end of the harmonic.
            printf("got pulse width of: %lf sec\n", elapsed);

            int harm_index = -1;

            for (int i = 0; i < HARMONIC_COUNT; i++) {
                if (mon->harm_widths[i] == 0) {
                    // If we find an empty value, we've reached the end of our tracked widths
                    mon->harm_widths[i] = elapsed;
                    harm_index = i;
                    break;
                } else {
                    double avg = mon->harm_widths[i] / (double)mon->harm_counts[i];
                    double range = avg * .25;
                    if (elapsed > (avg - range) && elapsed < (avg + range)) {
                        mon->harm_widths[i] += elapsed;
                        harm_index = i;
                        break;
                    }
                }
            }

            if (harm_index < 0) {
                printf("ERROR: failed to find harm_index for pulse: %lf", elapsed);
            }

            mon->harm_values[harm_index] += mon->freq;
            mon->harm_counts[harm_index]++;



            // if (mon->edge_count > ROLLING_COUNT) {
            //     // look for harmonics using duty cycle
            //     double duty = mon->harm_values[0] / (double)mon->harm_counts[0];
            //     // printf("checking duty base %lf for freq %lf:\n", duty, mon->freq);
            //     // double spacing = duty * .25;
            //     // double low = duty - spacing;
            //     // double high = duty + spacing;
            //     double high = duty * 1.1;
            //     double low = duty * .9;

            //     for (int i = 0; i < HARMONIC_COUNT; i++) {
            //         // double high = duty * 1.25;
            //         // double low = duty * .75;

            //         // printf("    checking duty %i: > %lf && < %lf\n", i, low, high);
            //         if (mon->freq > low && mon->freq < high) {
            //             mon->harm_counts[i]++;
            //             // mon->harm_values[i] += mon->freq;
            //             mon->harm_values[i] += (mon->harm_values[i] + mon->freq) / (double)mon->harm_counts[i];
            //             return;
            //         }
            //         // low += spacing;
            //         // high += spacing;
            //         // duty += spacing;
            //     }

            //     // printf("ERROR: freq %lf did not fall into any duty cycle\n", mon->freq);
            // } else {
            //     mon->avg_freq = (mon->total + mon->freq) / (double)mon->edge_count;
            //     mon->total += mon->avg_freq;
            //     mon->harm_counts[0]++;
            //     mon->harm_values[0] += mon->avg_freq;
            // }
        }

        // if (mon->print_elapsed >= PRINT_FREQ) {
        //     freq_mon_print(mon);
        //     mon->print_elapsed = 0;
        // }
    }
}

static void on_edge_change(uint gpio, uint32_t event_mask) {
    // TODO: allow for multiple concurrent monitors on different pins?
    // printf("irq event %i\n", event_mask);
    freq_mon_update(&current, (event_mask & GPIO_IRQ_EDGE_RISE) == GPIO_IRQ_EDGE_RISE, (event_mask & GPIO_IRQ_EDGE_FALL) == GPIO_IRQ_EDGE_FALL);
}

bool freq_mon_is_idle(freq_mon_t *mon) {
    return mon->start == 0 || us_to_s(time_us_64() - mon->last) > IDLE_ELAPSED;
}

freq_mon_t* freq_mon_begin(uint pin) {
    // if (freq_mon_is_idle(&current)) {
    //     printf("freq_mon is already running!!");
    //     return;
    // }
    freq_mon_reset(&current);
    current.pin = pin;
    gpio_set_irq_enabled_with_callback(pin, MONITOR_EDGE, true, &on_edge_change);
    return &current;
}

void freq_mon_end(freq_mon_t *mon) {
    gpio_set_irq_enabled_with_callback(mon->pin, MONITOR_EDGE, false, NULL);
}

void freq_mon_print(freq_mon_t *mon) {
    printf("FREQ=%lf, T/C=%lf/%i, skipped=%i, elapsed=%lf\n", mon->avg_freq, mon->total, mon->edge_count, mon->skip_count, us_to_s(time_us_64() - mon->start));
    double hc;
    for (int i = 0; i < HARMONIC_COUNT; i++) {
        hc = (double)mon->harm_counts[i];
        printf("    harmonic %i: F=%lf, PW=%lf, T/C=%lf / %li\n", 
            i, 
            mon->harm_values[i] / hc, 
            mon->harm_widths[i] / hc, 
            mon->harm_values[i], 
            mon->harm_counts[i]);
    }
    printf("\n\n");
}
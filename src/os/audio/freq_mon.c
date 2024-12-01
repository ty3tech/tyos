// #include "t3/audio/freq_mon.h"

// freq_mon_t *_freq_mon_current = NULL;
// uint8_t _freq_mon_instances_count = 0;
// freq_mon_t *_freq_mon_instances = NULL;

// static double us_to_s(uint64_t us) {
//     return (double)us / (1000 * 1000);
// }

// static bool within_range(double a, double b, double range) {
//     // TODO: implement generic util function for this
//     return false;
// }

// static void freq_mon_print_harmonics(freq_mon_t *mon) {
//     double hc;
//     for (int i = 0; i < HARMONIC_COUNT; i++) {
//         hc = (double)mon->harm[i].count;
//         printf("    harmonic[%i]: F=%lf, PW=%lf, M=%i, T/C=%lf / %li\n", 
//             i, 
//             mon->harm[i].value / hc, 
//             mon->harm[i].width / hc, 
//             mon->harm[i].merges,
//             mon->harm[i].value, 
//             mon->harm[i].count);
//     }
// }

// static void freq_mon_merge_harmonics(freq_mon_t *mon) {
//     mon->merge_attempts++;
//     if (mon->edge_count % HARMONIC_MERGE_DIV == 0) {
//         for (int a = 0; a < HARMONIC_COUNT; a++) {
//             double aw = mon->harm[a].width / (double)mon->harm[a].count;
//             double range = aw * HARMONIC_MERGE_RANGE;
//             for (int b = a + 1; b < HARMONIC_COUNT; b++) {
//                 if (mon->harm[b].count == 0) {
//                     break;
//                 } else if (a == b) {
//                     continue;
//                 }

//                 double bw = mon->harm[b].width / (double)mon->harm[b].count;
//                 int sanity = 0;

//                 while (bw >= (aw - range) && bw <= (aw + range)) {
//                     sanity++;
//                     if (sanity > 10) {
//                         printf("ERROR: while loop sanity check failed!\n");
//                         return;
//                     }
//                     // merge the two
//                     // printf("merging harmonics %i and %i...\n", a, b);
//                     // freq_mon_print_harmonics(mon);
 
//                     mon->merge_count++;
//                     mon->harm[a].merges++;
//                     mon->harm[a].count += mon->harm[b].count;
//                     mon->harm[a].value += mon->harm[b].value;
//                     mon->harm[a].width += mon->harm[b].width;
//                     mon->harm[a].merges += mon->harm[b].merges;

//                     for (int i = b; i < HARMONIC_COUNT; i++) {
//                         // shift remaining values over
//                         if (i == HARMONIC_COUNT - 1) {
//                             // printf("clearing harmonic %i...\n", i);
//                             mon->harm[i].count = 0;
//                             mon->harm[i].value = 0;
//                             mon->harm[i].width = 0;
//                             mon->harm[i].merges = 0;
//                             // freq_mon_print_harmonics(mon);
//                             break;
//                         } else {
//                             // printf("shifting harmonic left from %i to %i...\n", i + 1, i);
//                             mon->harm[i].count = mon->harm[i + 1].count;
//                             mon->harm[i].value = mon->harm[i + 1].value;
//                             mon->harm[i].width = mon->harm[i + 1].width;
//                             mon->harm[i].merges = mon->harm[i + 1].merges;
//                             // freq_mon_print_harmonics(mon);
//                         }
//                     }

//                     bw = mon->harm[b].width / (double)mon->harm[b].count;
//                 }
//             }
//         }
//     }
// }

// static void freq_mon_reset(freq_mon_t *mon) {
//     mon->was_idle = true;
//     mon->init_count = 0;
//     mon->total = 0;
//     mon->avg_freq = 0;
//     mon->freq = 0;
//     mon->raw_freq = 0;
//     mon->start = 0;
//     mon->last = 0;
//     mon->edge_count = 0;
//     mon->print_elapsed = 0;
//     mon->merge_attempts = 0;
//     mon->merge_count = 0;

//     for (int i = 0; i < HARMONIC_COUNT; i++) {
//         mon->harm[i].count = 0;
//         mon->harm[i].value = 0;
//         mon->harm[i].width = 0;
//         mon->harm[i].merges = 0;
//     }
// }

// static void freq_mon_update(freq_mon_t *mon) {
//     uint64_t now = time_us_64();
//     double elapsed = us_to_s(now - mon->last);

//     if (mon->last > 0) {
//         if (elapsed > IDLE_ELAPSED) {
//             freq_mon_reset(mon);
//             // printf("freq_mon_update: resetting monitor...\n\n");
//             return;
//         }
//     }
    
//     mon->print_elapsed += elapsed;
//     mon->last = now;

//     if (mon->start == 0) {
//         mon->start = now;
//     } else {
//         if (mon->init_count < FIRST_SAMPLES) {
//             mon->init_count++;
//         } else if (mon->init_count == FIRST_SAMPLES) {
//             mon->start = now;
//             mon->edge_count = 0;
//             mon->init_count++;
//         } else {
//             mon->edge_count++;
//             mon->freq = (double)mon->edge_count / us_to_s(now - mon->start);
//             mon->raw_freq = 1.0 / elapsed;
//             mon->avg_freq = (mon->total + mon->freq) / (double)mon->edge_count;
//             mon->total += mon->avg_freq;

//             int harm_index = -1;

//             for (int i = 0; i < HARMONIC_COUNT; i++) {
//                 if (mon->harm[i].width == 0) {
//                     // If we find an empty value, we've reached the end of our tracked widths
//                     mon->harm[i].width = elapsed;
//                     harm_index = i;
//                     break;
//                 } else {
//                     double avg = mon->harm[i].width / (double)mon->harm[i].count;
//                     if (avg > 1) {
//                         printf("erroneous harmonic detected");
//                         freq_mon_print_harmonics(mon);
//                     }
//                     double range = avg * HARMONIC_WIDTH_RANGE;
//                     if (elapsed > (avg - range) && elapsed < (avg + range)) {
//                         mon->harm[i].width += elapsed;
//                         // mon->harm[i].width += (mon->harm[i].width + elapsed) / ((double)mon->harm[i].count + 1);
//                         harm_index = i;
//                         break;
//                     }
//                 }
//             }

//             if (harm_index < 0) {
//                 // printf("ERROR: failed to find harm_index for pulse: %lf\n", elapsed);
//                 // freq_mon_print_harmonics(mon);
//                 return;
//             }

//             mon->harm[harm_index].count++;
//             mon->harm[harm_index].value += mon->freq;

//             if (mon->edge_count % HARMONIC_MERGE_DIV == 0) {
//                 // Uncomment to enable harmonics merging
//                 freq_mon_merge_harmonics(mon);
//             }
//         }

//         // if (mon->print_elapsed >= PRINT_FREQ) {
//         //     freq_mon_print(mon);
//         //     mon->print_elapsed = 0;
//         // }
//     }
// }

// static freq_mon_t *find_instance(uint gpio) {
//     for (uint8_t i = 0; i < _freq_mon_instances_count; i++) {
//         if (_freq_mon_instances[i].pin == gpio) {
//             return &_freq_mon_instances[i];
//         }
//     }
//     return NULL;
// }

// static void on_edge_change(uint gpio, uint32_t event_mask) {
//     freq_mon_t *mon = find_instance(gpio);

//     if (mon == NULL) {
//         raise_error_msgf("on_edge_change: unable to find freq_mon for gpio: %i", gpio);
//     }

//     if (sem_acquire_timeout_us(mon->lock, 500)) {
//         freq_mon_update(mon);
//         sem_release(mon->lock);
//     } else {
//         raise_error_msg("on_edge_change: failed to acquire lock");
//     }
// }

// bool freq_mon_is_idle(freq_mon_t *mon) {
//     return mon->start == 0 || us_to_s(time_us_64() - mon->last) > IDLE_ELAPSED;
// }

// freq_mon_t* freq_mon_begin_digital(uint pin) {
//     freq_mon_t *mon = (freq_mon_t*)mem->alloc(sizeof(freq_mon_t));
//     mon->lock = (semaphore_t*)mem->alloc(sizeof(semaphore_t));
//     mon->pin = pin;

//     if (_freq_mon_instances == NULL) {
//         _freq_mon_instances = mon;
//     } else {
//         freq_mon_t *tmp = (freq_mon_t*)mem->alloc((_freq_mon_instances_count + 1) * sizeof(freq_mon_t));
//         for (int i = 0; i < _freq_mon_instances_count; i++) {
//             tmp[i] = _freq_mon_instances[i];
//         }
//         tmp[_freq_mon_instances_count] = *mon;
//         free(_freq_mon_instances);
//         _freq_mon_instances = tmp;
//     }

//     freq_mon_reset(mon);
//     _freq_mon_instances_count++;

//     _freq_mon_current = mon;

//     sem_init(mon->lock, 1, 1);

//     gpio_set_irq_enabled_with_callback(pin, MONITOR_EDGE, true, &on_edge_change);

//     printf("initialized freq_mon on pin %i\n", pin);
//     return mon;
// }

// freq_mon_t* freq_mon_begin_analog(input_adc_t *input) {
    
// }


// void freq_mon_end(freq_mon_t *mon) {
//     gpio_set_irq_enabled_with_callback(mon->pin, MONITOR_EDGE, false, NULL);
// }

// void freq_mon_print(freq_mon_t *mon) {
//     printf("FREQ=%lf, T/C=%lf/%i, A/M=%i/%i, elapsed=%lf\n", 
//         mon->avg_freq, 
//         mon->total,
//         mon->edge_count, 
//         mon->merge_attempts, 
//         mon->merge_count, 
//         us_to_s(time_us_64() - mon->start));
//     freq_mon_print_harmonics(mon);
//     printf("\n\n");
// }
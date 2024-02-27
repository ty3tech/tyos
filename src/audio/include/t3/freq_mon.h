#pragma once

#include <stdlib.h>
#include "pico/stdlib.h"

#define ROLLING_COUNT 50
#define IDLE_ELAPSED .25
#define FIRST_SAMPLES 0
#define PRINT_FREQ .1
#define HARMONIC_COUNT 4
#define MONITOR_EDGE GPIO_IRQ_EDGE_FALL
#define STRING_LEN .66

typedef struct {
    uint pin;
    double total;
    uint32_t init_count;
    uint32_t edge_count;
    uint32_t prev_val;
    uint64_t start;
    uint64_t last;
    bool was_idle;
    double print_elapsed;
    double avg_freq;
    double freq;
    // double freqs[ROLLING_COUNT];
    uint32_t duty_counts[HARMONIC_COUNT];
    double duty_values[HARMONIC_COUNT];
} freq_mon_t;

freq_mon_t* freq_mon_begin(uint pin);
void freq_mon_end(freq_mon_t *mon);
bool freq_mon_is_idle(freq_mon_t *mon);
void freq_mon_print(freq_mon_t *mon);

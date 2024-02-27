#pragma once

#include <stdlib.h>
#include "pico/stdlib.h"

#define ROLLING_COUNT 0
#define IDLE_ELAPSED .25
#define FIRST_SAMPLES 10
#define PRINT_FREQ 1
#define HARMONIC_COUNT 8
#define HARMONIC_WIDTH_RANGE .5
#define HARMONIC_MERGE_RANGE .35
// #define MONITOR_EDGE GPIO_IRQ_EDGE_FALL | GPIO_IRQ_EDGE_RISE
#define MONITOR_EDGE GPIO_IRQ_EDGE_RISE
#define HARMONIC_MERGE_DIV 50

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
    int32_t skip_count;
    // double freqs[ROLLING_COUNT];
    uint32_t harm_counts[HARMONIC_COUNT];
    double harm_widths[HARMONIC_COUNT];
    double harm_values[HARMONIC_COUNT];
    // uint64_t harm_last[HARMONIC_COUNT];
} freq_mon_t;

freq_mon_t* freq_mon_begin(uint pin);
void freq_mon_end(freq_mon_t *mon);
bool freq_mon_is_idle(freq_mon_t *mon);
void freq_mon_print(freq_mon_t *mon);

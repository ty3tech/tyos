// #pragma once

// #include "t3/core.h"
// #include "pico/sem.h"
// #include "t3/io/pins.h"


// #define IDLE_ELAPSED .05
// #define FIRST_SAMPLES 0
// #define PRINT_FREQ 1
// #define HARMONIC_COUNT 8
// #define HARMONIC_WIDTH_RANGE .5
// #define HARMONIC_MERGE_RANGE .5
// #define MONITOR_EDGE GPIO_IRQ_EDGE_RISE
// #define HARMONIC_MERGE_DIV 20

// typedef struct {
//     uint32_t count;
//     double width;
//     double value;
//     uint32_t merges;
// } harmonic_mon_t;

// typedef struct {
//     semaphore_t *lock;
//     uint pin;
//     double total;
//     uint32_t init_count;
//     uint32_t edge_count;
//     uint32_t prev_val;
//     uint64_t start;
//     uint64_t last;
//     bool was_idle;
//     double print_elapsed;
//     double avg_freq;
//     double freq;
//     double raw_freq;
//     harmonic_mon_t harm[HARMONIC_COUNT];
//     uint32_t merge_attempts;
//     uint32_t merge_count;
// } freq_mon_t;

// typedef struct {
//     // TODO:
// } freq_mon_analog_t;

// freq_mon_t* freq_mon_begin_digital(uint pin);
// void freq_mon_end(freq_mon_t *mon);
// bool freq_mon_is_idle(freq_mon_t *mon);
// void freq_mon_print(freq_mon_t *mon);
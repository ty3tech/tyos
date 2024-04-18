#include "gtr_pal.h"
#include "t3/mcp3200.h"
#include "t3/peak_detect.h"

#define PEAK_DETECT_IDLE_LIMIT 20



void run_peak_detect() {
    mcp3200_t *adc = mcp3200_create(MCP3202, 2, 3, 4, 5, mcp3200_get_max_baud_rate(3.3));
    printf("ADC baud_rate: %i\n", spi_get_baudrate(adc->spi));
    input_adc_t *input = mcp3200_get_pin(adc, 0);
    stopwatch_init(&clock, TIME_PREC_US, true);
    stopwatch_timer_t *timer = stopwatch_timer_create(clock, "peak_detect", 50, TIME_PREC_MS, true);
    
    bool is_idle = true, was_idle = true;
    peak_detector_t *pd = peak_detect_start(input, clock, true);
    freq_base_t last_freq = 0;

    while (is_running) {
        stopwatch_update(clock);
        peak_detect_update(pd);
        
        if (is_idle && pd->idle_count < PEAK_DETECT_IDLE_LIMIT) {
            is_idle = false;
            // printf("\npeak_detect resuming\n");
            peak_detect_reset(pd);
        } else if (!is_idle && pd->idle_count >= PEAK_DETECT_IDLE_LIMIT) {
            is_idle = true;
            // printf("\npeak_detect idle...\n");
        }

        if (pd->last_freq != last_freq) {
            printf("FREQ[%i]: %0.2f, AVG: %0.2f, HIGH: %0.2f, LOW: %0.2f, SMP: %i, SPS: %0.2f\n", pd->count, pd->last_freq, pd->avg_freq.value, 
                pd->last_freq_high, pd->last_freq_low, pd->samples->count, counter_per_second(pd->samples));
            last_freq = pd->last_freq;
        }
    }
}


void peak_detect() {
    // TODO: async processor with main loop
    run_peak_detect();
}
#include "gtr_pal.h"
#include "hardware/dma.h"
#include "hardware/adc.h"
#include "t3/io.h"
#include "t3/mcp3200.h"

#define SAMPLE_RATE 20000
#define CAPTURE_CHANNEL 0
#define DC_OFFSET .5f

uint dma_ch;
dma_channel_config dma_cfg;
float cap_buf[FFT_SAMPLE_SIZE];
spectrum_analyzer_t *spectrum = NULL;
uint32_t sample_num = 0;
mcp3200_t *adc = NULL;

static void take_sample() {
    debug("spectrum_analyzer taking sample %i", sample_num);
    int read = mcp3200_readf(adc, 0, cap_buf, FFT_SAMPLE_SIZE, 0);
    debug("spectrum_analyzer read %i values", read);
}

static void run_spectrum_analyzer() {
    __ready_async();
    __wait_async();

    spectrum = spectrum_create(SAMPLE_RATE, 1.0f, .1f, false);
    adc = mcp3200_create(MCP3202, 2, 3, 4, 5, mcp3200_get_max_baud_rate(3.3));

    float sum = 0;
    uint8_t max = 0;
    uint8_t min = 0;
    float avg = 0;


    while (is_running) {
        output_pin_set_active(led_yellow, false);
        take_sample();
        sum = 0;
        // max = 0;
        // min = UINT8_MAX;
        // // printf("taking sample %i...\n");
        
        for (int i = 0; i < FFT_SAMPLE_SIZE; i++) {
            // if (cap_buf[i] > max) {
            //     max = cap_buf[i];
            // }
            // if (cap_buf[i] < min) {
            //     min = cap_buf[i];
            // }
            // sum += ((float)cap_buf[i]) / UINT8_MAX;
            sum += cap_buf[i];
        }

        avg = sum / FFT_SAMPLE_SIZE;
        // printf("sample sum/avg/min/max: %0.2f / %0.2f / %i / %i\n", sum, avg, min, max);

        for (int i = 0; i < FFT_SAMPLE_SIZE; i++) {
            // float v =(float)cap_buf[i] - avg;
            // printf("converted adc sample: %i from %i to %f, avg=%f\n", i, cap_buf[i], v, avg);
            // spectrum_capture_sample(spectrum, fabsf(((float)cap_buf[i] - avg)));
            // spectrum_capture_sample(spectrum, fabsf(((float)cap_buf[i] - avg) / UINT8_MAX));
            spectrum_capture_sample(spectrum, fabsf(cap_buf[i] - avg));
        }

        // debug("computing sample %i...", sample_num);
        sample_num++;
        // begin capturing next sample while we process this one

        spectrum_compute(spectrum);
    }

    exit_async(RETVAL_NORMAL);
}

static void analyze_spectrum_loop() {
    debug("starting analyze_spectrum loop");
    bool was_idle = true;
    bool is_idle = true;
    double last_freq;
    double freq;
    float df = 1.0;
    int i;

    float max_atten = (float)SN76489_MAX_ATTEN;

    while (is_running) {
        is_idle = spectrum->is_idle;
        freq = spectrum->main_freqs[0].freq;

        if (is_idle && !was_idle) {
            sn76489_set_atten(synth, 0, SN76489_ATTEN_MUTE);
            sn76489_set_atten(synth, 1, SN76489_ATTEN_MUTE);
            sn76489_set_atten(synth, 2, SN76489_ATTEN_MUTE);
            output_pin_set_active(led_yellow, false);
            // printf("tone changed to idle\n");
        } else if (!is_idle && freq >= synth->min_tone && freq <= synth->max_tone) {
            if (was_idle) {
                output_pin_set_active(led_yellow, false);
            }
            if (freq != last_freq) {
                debug("tone changed to %0.2f", freq);
            }
            // sn76489_set_atten(synth, 0, 0);
            // sn76489_set_tone(synth, 0, (uint16_t)spectrum->main_freqs[0].freq);
            // sn76489_set_atten(synth, 1, 8);
            // sn76489_set_tone(synth, 1, (uint16_t)spectrum->main_freqs[1].freq);
            // sn76489_set_atten(synth, 2, 12);
            // sn76489_set_tone(synth, 2, (uint16_t)spectrum->main_freqs[2].freq);
            df = 1.0;
            for (i = 0; i < 3; i++) {
                sn76489_set_tone(synth, i, (uint16_t)spectrum->main_freqs[i].freq);
                // sn76489_set_atten(synth, i, (uint8_t)(max_atten - (max_atten * spectrum->main_freqs[i].rel_pwr)));
                sn76489_set_atten(synth, i, (uint8_t)((max_atten - (max_atten * spectrum->main_freqs[i].rel_pwr)) * df));
                // df *= .5;
            }
            // sn76489_set_tone(synth, 0, (uint16_t)freq);
            // sn76489_set_atten(synth, 0, 8);

            // sn76489_set_tone(synth, 1, (uint16_t)_main_freq_mon->raw_freq);
            // sn76489_set_atten(synth, 1, 8);
        }

        last_freq = freq;
        was_idle = is_idle;

        sleep_ms(1);
    }
}

void analyze_spectrum() {
    run_async("analyze_spectrum", run_spectrum_analyzer);

    analyze_spectrum_loop();
}
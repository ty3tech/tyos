#include "t3/audio/spectrum.h"
#include "t3/math.h"
#include "t3/core/log.h"
#include "t3/sys/kernel.h"
// TODO: HAL


#if OS_CAPS(AUDIO_SPECTRUM)


#define LOG_DEBUG 0


static void __spectrum_sample_reset(spectrum_analyzer_t *self) {
    self->N = 0;
    self->state = SPECTRUM_STATE_IDLE;
}

static void __spectrum_result_reset(spectral_freq_t *result) {
    result->abs_pwr = 0;
    result->freq = 0;
    result->index = 0;
    result->rel_pwr = 0;
}

void spectrum_reset(spectrum_analyzer_t *self) {
    __spectrum_sample_reset(self);
    for (int32_t i = 0; i < SPECTRUM_MAIN_FREQ_COUNT; i++) {
        __spectrum_result_reset(&self->main_freqs[i]);
        __spectrum_result_reset(&self->avg_freqs[i]);
        __spectrum_result_reset(&self->totals[i]);
    }
    self->is_idle = true;
    self->compute_cnt = 0;
    self->avg_freq = 0;
    self->total_power = 0;
    self->state = SPECTRUM_STATE_IDLE;
}

static void __print_result(spectrum_analyzer_t *self, int32_t i, bool print_neighbors) {
    debug("FREQ["INT32_FMT"]: I="INT32_FMT", F=%0.2f, AP=%0.2f, RP=%0.2f", i, self->main_freqs[i].index, self->main_freqs[i].freq, 
        self->main_freqs[i].abs_pwr, self->main_freqs[i].rel_pwr);
    
    if (print_neighbors) {
        debug("  FREQ[%"INT32_FMT"-1] I/F/AP: %"INT32_FMT" / %"INT32_FMT" / %0.2f / %0.2f", i, self->main_freqs[i].index - 1, 
            self->fft_freqs[self->main_freqs[i].index - 1], self->samples[self->main_freqs[i].index - 1]);
        debug("  FREQ[%"INT32_FMT"+1] I/F/AP: %"INT32_FMT" / %"INT32_FMT" / %0.2f / %0.2f", i, self->main_freqs[i].index + 1, 
            self->fft_freqs[self->main_freqs[i].index + 1], self->samples[self->main_freqs[i].index + 1]);
    }
}

static void __print_all_results(spectrum_analyzer_t *self) {
    debug("!!==== compute_cnt: %"UINT32_FMT" ====!!", self->compute_cnt);
    for (int32_t i = 0; i < SPECTRUM_MAIN_FREQ_COUNT; i++) {
        __print_result(self, i, true);
    }
}

static void __spectrum_result_validate(spectrum_analyzer_t *self, int32_t index) {
    spectral_freq_t *result = &self->main_freqs[index];

    if (isnanf(result->abs_pwr) || result->abs_pwr < 0) {
        debug("freq[%"INT32_FMT"]: invalid abs_pwr: %0.2f", index, result->abs_pwr);
        __print_all_results(self);
    } else if (isnanf(result->rel_pwr) || result->rel_pwr < 0 || result->rel_pwr > 1) {
        debug("freq[%"INT32_FMT"]: invalid rel_pwr: %0.2f", index, result->rel_pwr);
        __print_all_results(self);
    } else if (isnanf(result->freq) || result->freq < 0 || result->freq > self->max_freq || result->freq < self->min_freq) {
        debug("freq[%"INT32_FMT"]: invalid freq: %0.2f", index, result->freq);
        __print_all_results(self);
    } else if (result->index < 0 || result->index > FFT_SAMPLE_SIZE / 2) {
        debug("freq[%"INT32_FMT"]: invalid index: %"INT32_FMT"", index, result->index);
        __print_all_results(self);
    }
}

static void __combine_results(spectral_freq_t *prev, float freq, float power) {
#if LOG_DEBUG
    debug("combining result (f=%0.2f ap=%0.2f) with (f=%0.2f, ap=%02f)", prev->freq, prev->abs_pwr, freq, power);
#endif
    prev->abs_pwr = (prev->abs_pwr + power) / 2;
    prev->freq = (prev->freq + freq) / 2;
}

static void __adjust_freq(spectrum_analyzer_t *self, int32_t i) {
    float prev_freq, prev_pow, next_freq, next_pow, pdiff, fdiff, init_freq, init_pwr;
    int32_t ito;
    spectral_freq_t *from = &self->main_freqs[i];

    prev_freq = self->fft_freqs[from->index - 1];
    prev_pow = self->samples[from->index - 1];
    next_freq = self->fft_freqs[from->index + 1];
    next_pow = self->samples[from->index + 1];

    if (prev_pow > next_pow) {
        ito = from->index - 1;
    } else {
        ito = from->index + 1;
    }

    float target_freq = self->fft_freqs[ito];
    float target_pow = self->samples[ito];
    pdiff = target_pow / from->abs_pwr;

    if (pdiff > 1) {
#if LOG_DEBUG
        debug("replaced freq[%"INT32_FMT"] (%0.2f/%0.2f) with[%"INT32_FMT"] (%0.2f/%0.2f)", from->index, from->freq, from->abs_pwr,
            ito, target_freq, target_pow);
#endif
        from->abs_pwr = target_pow;
        from->freq = target_freq;
        from->index = ito;
    } else if (pdiff > 0) {
        fdiff = target_freq - from->freq;
        fdiff *= pdiff;
        pdiff = target_pow * pdiff;

        init_freq = from->freq;
        init_pwr = from->abs_pwr;

        from->freq += fdiff;
        from->abs_pwr += pdiff;

#if LOG_DEBUG
        debug("adjusted freq[%"INT32_FMT"] by %0.2f toward[%"INT32_FMT"] %0.2f, from: %0.2f to %0.2f", from->index, fdiff, ito, target_freq, init_freq, from->freq);
        debug("adjusted pwr[%"INT32_FMT"] by %0.2f toward[%"INT32_FMT"] %0.2f, from: %0.2f to %0.2f", from->index, pdiff, ito, target_pow, init_pwr, from->abs_pwr);
#endif
    } else {
#if LOG_DEBUG
        debug("skipped adjust freq[%"INT32_FMT"] (%0.2f/%0.2f), pdiff=%0.2f", from->index, from->freq, from->abs_pwr, pdiff);
#endif
    }
}

static void __promote_result(spectrum_analyzer_t *self, int32_t index) {
    int32_t offset = 1;

    while (index > 0 && self->main_freqs[index].abs_pwr > self->main_freqs[index - 1].abs_pwr) {
        spectral_freq_t *replace = &self->main_freqs[index - 1];
        self->main_freqs[index - 1] = self->main_freqs[index];
        self->main_freqs[index] = *replace;
        index -= 1;
#if LOG_DEBUG
        debug("promoted result %"INT32_FMT" to %"INT32_FMT", and %"INT32_FMT" to %"INT32_FMT"", index, index - 1, index - 1, index);
#endif
    }
}

static void __compute_frame(spectrum_analyzer_t *self) {
    self->state = SPECTRUM_STATE_ANALYZING;
#if STFT_ENABLED
    self->stft->slide(self->stft, self->frame, STFT_HOP_LENGTH);
    self->stft->get(self->stft, self->output);
#else
#ifdef FFT_IMPL_KISSFFT
    kiss_fftr(self->cfg, self->samples, self->output);
#else
    rfft_forward(self->fft_plan, self->samples, 1.);
#endif
#endif
    
    int32_t i;
    float freq = 0;
    float max1 = 0, max2 = 0, max3 = 0, max4 = 0;
    int32_t imax1 = 0, imax2 = 0, imax3 = 0, imax4 = 0;
    float power = 0;
    for (i = 0; i < FFT_SAMPLE_SIZE / 2; i++) {
        freq = self->fft_freqs[i];

        if (freq < self->min_freq || freq > self->max_freq) {
            // debug("sample "INT32_FMT": invalid freq: %0.2f", i, freq);
            self->samples[i] = 0;
            continue;
        }
#ifdef FFT_IMPL_KISSFFT
        power = self->output[i].r * self->output[i].r + self->output[i].i * self->output[i].i;
#else
        power = self->output[i] * self->output[i];
#endif

        if (isnanf(power) || isinff(power) || power < 0) {
            power = 0;
        }
        self->samples[i] = power;
        // debug("sample["INT32_FMT"]|freq[%0.2f]: in=%0.2f, out=%0.2f", i, self->freq_res * i, self->samples[i], power);
        
        if (power > max1) {
            max4 = max3;
            imax4 = imax3;
            max3 = max2;
            imax3 = imax2;
            max2 = max1;
            imax2 = imax1;
            max1 = power;
            imax1 = i;
            // debug("new max1[%0.2f]: p=%0.2f, r=%0.2f, i=%0.2f", self->fft_freqs[i], power, self->output[i].r, self->output[i].i);
        } else if (power > max2) {
            max4 = max3;
            imax4 = imax3;
            max3 = max2;
            imax3 = imax2;
            max2 = power;
            imax2 = i;
            // debug("new max2[%0.2f]: p=%0.2f, r=%0.2f, i=%0.2f", self->fft_freqs[i], power, self->output[i].r, self->output[i].i);
        } else if (power > max3) {
            max4 = max3;
            imax4 = imax3;
            max3 = power;
            imax3 = i;
            // debug("new max3[%0.2f]: p=%0.2f, r=%0.2f, i=%0.2f", self->fft_freqs[i], power, self->output[i].r, self->output[i].i);
        } else if (power > max4) {
            max4 = power;
            imax4 = i;
            // debug("new max4[%0.2f]: p=%0.2f, r=%0.2f, i=%0.2f", self->fft_freqs[i], power, self->output[i].r, self->output[i].i);
        }
    }

    float total_pwr = max1 + max2 + max3 + max4;
    self->total_power = total_pwr;
    self->avg_freq = (self->fft_freqs[imax1] + self->fft_freqs[imax2] + self->fft_freqs[imax3]) / 3;
#if LOG_DEBUG
    debug("TOTAL_PWR: %f / %f < %0.2f", total_pwr, self->dynamic_range, self->idle_threshold);
#endif

    if ((self->compute_cnt > 0) && (total_pwr < self->idle_threshold)) {
        if (self->compute_cnt > 0) {
#if LOG_DEBUG
            debug("PWR: %f / %f < %0.2f", total_pwr, self->dynamic_range, self->idle_threshold);
#endif
            spectrum_reset(self);
        }
    } else if ((self->compute_cnt > 0) && (max1 <= 0)) {
        if (self->compute_cnt > 0) {
#if LOG_DEBUG
            debug("MAX1: %f <= 0, total_pwr=%0.2f / %0.2f", max1, total_pwr, self->idle_threshold);
#endif
            spectrum_reset(self);
        }
    } else if (total_pwr > self->active_threshold) {
        
#if LOG_DEBUG
        debug("FFT: idle_thresh=%0.2f, total_power=%0.2f", self->idle_threshold, total_pwr);
#endif
        self->is_idle = false;

        float maxes[SPECTRUM_MAIN_FREQ_COUNT] = { max1, max2, max3, max4 };
        int32_t imaxes[SPECTRUM_MAIN_FREQ_COUNT] = { imax1, imax2, imax3, imax4 };
        float adj_freq = 0, adj_abs_pwr = 0;
        bool merged = false;

#if LOG_DEBUG
        // if (self->compute_cnt <= 0) {
        //     debug("PWR: %f / %f > %0.2f", total_pwr, self->dynamic_range, self->idle_threshold);
            
        //     for (i = 0; i < 4; i++) {
        //         debug(" * freq"INT32_FMT": f=%0.2f,i="INT32_FMT"", i, maxes[i], imaxes[i]);
        //     }

        //     for (i = 0; i < FFT_SAMPLE_SIZE; i++) {
        //         debug("   [%0.2fhz]=%0.2f pwr", self->fft_freqs[i], self->samples[i]);
        //     }
        // }
#endif
        // debug("FFT: idle_thresh=%0.2f, total_power=%0.2f", idle_thresh, total_pwr);

        if (self->adjust_analysis && self->compute_cnt > 0) {
#if LOG_DEBUG
            debug("++ merging results");
#endif
            for (int32_t ii = 0; ii < SPECTRUM_MAIN_FREQ_COUNT; ii++) {
                merged = false;

                for (i = 0; i < SPECTRUM_MAIN_FREQ_COUNT; i++) {
                    // try to merge with existing freq first
                    if (self->main_freqs[i].index == imaxes[ii]) {
                        adj_freq = self->fft_freqs[imaxes[ii]];
                        adj_abs_pwr = maxes[ii];
                        
                        __combine_results(&self->main_freqs[i], adj_freq, adj_abs_pwr);

                        __adjust_freq(self, i);
                        // adj_rel_pwr = adj_abs_pwr / total_pwr;
                        
                        merged = true;
                        // debug("combined freq["INT32_FMT"] %0.2f with new result", imaxes[ii], self->fft_freqs[imaxes[ii]]);
                        __promote_result(self, i);
                        break;
                    }
                }

                if (!merged) {
                    // if not found, see if it overpowers any existing freq
                    for (i = 0; i < SPECTRUM_MAIN_FREQ_COUNT; i++) {
                        if (maxes[ii] > self->main_freqs[i].abs_pwr) {
                            // debug("replacing freq["INT32_FMT"] %0.2f with new freq["INT32_FMT"]: %0.2f", i, self->main_freqs[i].freq, imaxes[ii], self->fft_freqs[imaxes[ii]]);
                            self->main_freqs[i].abs_pwr = maxes[ii];
                            self->main_freqs[i].index = imaxes[ii];
                            self->main_freqs[i].freq = self->fft_freqs[imaxes[ii]];
                            merged = true;
                            __promote_result(self, i);
                            break;
                        }
                    }
                }

                // if (!merged) {
                //     debug("unable to merge freq["INT32_FMT"] I/F/AP: "INT32_FMT" / %0.2f / %0.2f", ii, imaxes[ii], self->fft_freqs[imaxes[ii]], maxes[ii]);
                // }
            }

            total_pwr = 0;
            for (i = 0; i < SPECTRUM_MAIN_FREQ_COUNT; i++) {
                total_pwr += self->main_freqs[i].abs_pwr;
            }

            for (i = 0; i < SPECTRUM_MAIN_FREQ_COUNT; i++) {
                self->main_freqs[i].rel_pwr = self->main_freqs[i].abs_pwr / total_pwr;
            }
        } else {
#if LOG_DEBUG
            debug("++ creating new results");
#endif
            self->main_freqs[0].abs_pwr = max1;
            self->main_freqs[0].rel_pwr = max1 / total_pwr;
            self->main_freqs[0].freq = self->fft_freqs[imax1];
            self->main_freqs[0].index = imax1;
            self->main_freqs[1].abs_pwr = max2;
            self->main_freqs[1].rel_pwr = max2 / total_pwr;
            self->main_freqs[1].freq = self->fft_freqs[imax2];
            self->main_freqs[1].index = imax2;
            self->main_freqs[2].abs_pwr = max3;
            self->main_freqs[2].rel_pwr = max3 / total_pwr;
            self->main_freqs[2].freq = self->fft_freqs[imax3];
            self->main_freqs[2].index = imax3;
            self->main_freqs[3].abs_pwr = max4;
            self->main_freqs[3].rel_pwr = max4 / total_pwr;
            self->main_freqs[3].freq = self->fft_freqs[imax4];
            self->main_freqs[3].index = imax4;

            total_pwr = 0;

            for (i = 0; i < SPECTRUM_MAIN_FREQ_COUNT; i++) {
                __adjust_freq(self, i);

                total_pwr += self->main_freqs[i].abs_pwr;
            }
        }
        
        for (i = 0; i < SPECTRUM_MAIN_FREQ_COUNT; i++) {
            self->main_freqs[i].rel_pwr = self->main_freqs[i].abs_pwr / total_pwr;

#if LOG_DEBUG
            // __spectrum_result_validate(self, i);
#endif
        }

#if LOG_DEBUG
        for (i = 0; i < SPECTRUM_MAIN_FREQ_COUNT; i++) {
            debug("FREQ["INT32_FMT"] I/F/AP/RP:     %"INT32_FMT" / %0.2f / %0.2f / %0.2f", 
                i, self->main_freqs[i].index, self->main_freqs[i].freq, 
                self->main_freqs[i].abs_pwr, self->main_freqs[i].rel_pwr);
            debug("  FREQ["INT32_FMT"-1] I/F/AP/RP: %"INT32_FMT" / %0.2f / %0.2f / %0.2f", i, self->main_freqs[i].index - 1, self->fft_freqs[self->main_freqs[i].index - 1], 
                self->samples[self->main_freqs[i].index - 1], self->samples[self->main_freqs[i].index - 1] / total_pwr);
            debug("  FREQ["INT32_FMT"+1] I/F/AP/RP: %"INT32_FMT" / %0.2f / %0.2f / %0.2f", i, self->main_freqs[i].index + 1, self->fft_freqs[self->main_freqs[i].index + 1], 
                self->samples[self->main_freqs[i].index + 1], self->samples[self->main_freqs[i].index + 1] / total_pwr);
        }

        debug("");
#endif
        self->compute_cnt++;
    }
    
    __spectrum_sample_reset(self);
}

spectrum_analyzer_t *spectrum_create(spectrum_analyzer_config_t *config) {
    spectrum_analyzer_t *self = (spectrum_analyzer_t*)mem->alloc(sizeof(spectrum_analyzer_t));
    if (try(spectrum_init(self, config))) {
        return self;
    } else {
        mem->free(self);
        return NULL;
    }
}

code_t spectrum_init(spectrum_analyzer_t *self, spectrum_analyzer_config_t *config) {
    if (config == NULL) {
        config = &SPECTRUM_CONFIG();
    }
    
    self->state = SPECTRUM_STATE_UNINITIALIZED;
    self->sample_rate = config->sample_rate;
    self->amplitude = config->amplitude;
    self->auto_compute = config->auto_compute;
    self->compute_cnt = 0;
    self->is_idle = true;
    self->adjust_analysis = config->adjust_analysis;
    self->min_freq = config->min_freq;
    self->max_freq = config->max_freq;

    self->idle_threshold = (self->amplitude * config->idle_threshold_factor) * config->power_modifier;
    self->active_threshold = (self->amplitude * config->active_threshold_factor) * config->power_modifier;
    self->dynamic_range = (self->amplitude * config->dynamic_range_factor) * config->power_modifier;
    int32_t i;

    // freq resolution determines the frequencies of each fft bin and space between them
#if STFT_ENABLED
    self->freq_res = sample_rate / STFT_WINDOW_SIZE;
    for (i = 0; i < STFT_WINDOW_SIZE; i++) {
        self->fft_freqs[i] = self->freq_res * i;
        // debug("added freq: %f", self->fft_freqs[i]);
    }

    self->stft = create_stft(STFT_WINDOW_SIZE);
    for (i = 0; i < STFT_FRAME_SIZE; i++) {
        self->frame[i] = 0;
    }
#else
    self->freq_res = config->sample_rate / FFT_SAMPLE_SIZE;
    for (i = 0; i < FFT_SAMPLE_SIZE; i++) {
        self->fft_freqs[i] = self->freq_res * i;
        // debug("added freq: %f", self->fft_freqs[i]);
    }
#endif

#ifdef FFT_IMPL_KISSFFT
        self->cfg = kiss_fftr_alloc(FFT_SAMPLE_SIZE, false, 0, 0);
#else
        self->fft_plan = make_rfft_plan(FFT_SAMPLE_SIZE);
        self->output = self->samples;
#endif

#if OS_CAPS(CORE_PROPS)
    prop_init(&self->idle_thresh_prop, &PROP_CONFIG(.name = "spectrum_idle_threshold", .datatype = DATATYPE_FLOAT32, .pvalue = &self->idle_threshold, .description = "idle threshold for spectrum analyzer"));
    prop_init(&self->active_thresh_prop, &PROP_CONFIG(.name = "spectrum_active_threshold", .datatype = DATATYPE_FLOAT32, .pvalue = &self->active_threshold, .description =  "active threshold for spectrum analyzer"));
    prop_init(&self->dyn_range_prop, &PROP_CONFIG(.name = "spectrum_dynamic_range", .datatype = DATATYPE_FLOAT32, .pvalue = &self->dynamic_range, .description =  "dynamic range for spectrum analyzer"));
#endif

    spectrum_reset(self);

    return CODE_SUCCESS;
}

float spectrum_get_dynamic(spectrum_analyzer_t *self, float freq, float abs_pwr) {
    float dadj = 1.0 + (freq_get_curve(freq));
    return log7f(abs_pwr / self->dynamic_range) * dadj;
}

void spectrum_compute(spectrum_analyzer_t *self) {
    if (self->state != SPECTRUM_STATE_CAPTURING) {
        error(CODE_INVALID_STATE, "spectrum not in capturing state");
        return;
    }

    // TODO: use dma
#if STFT_ENABLED
    for (int32_t i = 0; i < STFT_WINDOW_COUNT; i++) {
        memt3copy(self->samples, 0, self->frame, STFT_WINDOW_PAD, STFT_WINDOW_SIZE);
        __compute_frame(self);
    }
#else
    __compute_frame(self);
#endif
}

code_t spectrum_begin_capture(spectrum_analyzer_t *self) {
    if (self->state != SPECTRUM_STATE_IDLE) {
        return error(CODE_INVALID_STATE, "spectrum not in idle state, state="INT32_FMT"", self->state);
    }

    __spectrum_sample_reset(self);
    self->start = sys.clk.ticks; // get_ticks();
    self->state = SPECTRUM_STATE_CAPTURING;

    return CODE_SUCCESS;
}

void spectrum_capture_sample(spectrum_analyzer_t *self, float v) {
    if (self->state != SPECTRUM_STATE_CAPTURING) {
        error(CODE_INVALID_STATE, "spectrum not in capturing state");
        return;
    }

    self->samples[self->N] = v;
    // self->samples[self->N].re = v;
    // self->samples[self->N].im = v;
    self->N++;

    // if (self->N % 100 == 0) {
    //     debug("captured "INT32_FMT" samples", self->N);
    // }

    if (self->auto_compute && self->N >= FFT_SAMPLE_SIZE) {
        spectrum_compute(self);
    }
}

void spectrum_dispose(spectrum_analyzer_t **self) {
    if (self && *self) {
        free(*self);
        self = NULL;
    }
}

#endif
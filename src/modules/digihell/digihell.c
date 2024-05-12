#include "t3/modules/digihell/module.h"
// #include "hardware/dma.h"
// #include "hardware/adc.h"
#include "t3/io/pins.h"
#include "t3/math.h"
#include "t3/audio/spectrum.h"
#include "t3/audio/effects.h"
#include "t3/audio/music.h"
#include "t3/io/dma.h"

#define SAMPLE_RATE 10000
#define CAPTURE_CHANNEL 0
#define GTR_CHANNELS 3

typedef struct
{
    playback_source_t base;
    sound_t sound1;
    sound_t sound2;
    sound_t sound3;
    sound_t *sounds[GTR_CHANNELS];
    freq_base_t last_freq;
    freq_base_t main_freq;
    freq_base_t freqs[GTR_CHANNELS];
    bool was_idle;
    bool is_idle;
} gtr_source_t;

sn74595_t shift_reg;
dma_channel_t *dma;
inst_num_t dma_ch;
// dma_channel_config dma_cfg;
uint8_t cap_buf[FFT_SAMPLE_SIZE];
spectrum_analyzer_t spectrum;
uint32_t sample_num = 0;
gtr_source_t gtr;

float sum = 0;
uint8_t max = 0;
uint8_t min = 0;
float avg = 0;
jmp_buf ex_jmp;

static int __exception(jmp_t jmp)
{
    int r = setjmp(jmp);

    if (r != 0)
    {
        debug("digihell exception caught: %i", r);
    }

    return r;
}

static code_t __take_sample()
{
    // debug("spectrum_analyzer taking sample %i", sample_num);
    // debug("taking sample %i...", sample_num);
    return dma_ch_start(dma);

    // adc_fifo_drain();
    // adc_run(false);
    // dma_channel_configure(dma_ch, &dma_cfg, cap_buf, &adc_hw->fifo, FFT_SAMPLE_SIZE, true);
    // adc_run(true);
}

static code_t __init_dma()
{
    memset(&cap_buf, 0, FFT_SAMPLE_SIZE);

    debug("claiming dma channel");
    if (!try_catch(__exception, board_claim_available_dma_ch(sys.board, &dma)))
    {
        return CODE_INIT_FAIL;
    }
    
    debug("dma channel claimed: %i", dma->channel);
    // if (!try_catch(__exception, board_claim_dma_ch(sys.board, dma_ch, &dma))) {
    //     return CODE_INIT_FAIL;
    // }

    float div = adc_calc_clock_div(SAMPLE_RATE);
    debug("setting adc clock div to %f", div);
    hal_adc_set_clock_div(div);
    sleep(1000, TIME_PREC_MS);

    debug("initializing dma channel");
    dma->src.auto_increment = false;
    dma->dst.auto_increment = true;
    if (!try_catch(__exception, dma_ch_init(dma, DMA_PERIPH_ADC, &sys.board->adc[0].channel,
                                            DMA_PERIPH_RAM, &cap_buf, DMA_WORD_SIZE_8, FFT_SAMPLE_SIZE, NULL)))
    {
        return CODE_INIT_FAIL;
    }

    debug("sprectrum analyzer init complete");

    return CODE_SUCCESS;
}

static code_t __spectrum_analyzer_init(proc_t *proc)
{
    // spectrum = spectrum_create(SAMPLE_RATE, 100000.0f, 1.0f, false);
    debug("initializing spectrum");
    if (!try_catch(__exception, spectrum_init(&spectrum, SAMPLE_RATE, 1.0f, .1f, false)))
    {
        return CODE_INIT_FAIL;
    }

    code_t result = __init_dma();

    // if (result == CODE_SUCCESS) {
    //     debug("waiting for first sample...");
    //     hal_dma_ch_await(dma, 0);
    // }

    try_catch(__exception, __take_sample());
    // debug("waiting for first sample...");
    // dma_ch_await(dma, 0);

    // debug("first sample aquired");

    return result;

    // debug("claiming dma channel");
    // if (!try_catch(__exception, board_claim_dma(sys.board, 0, &dma))) {
    //     return CODE_INIT_FAIL;
    // }

    // debug("initializing dma channel");
    // if (!try_catch(__exception, dma_ch_init(dma, DMA_PERIPH_ADC, &sys.board->adc[0].channel,
    //     DMA_PERIPH_RAM, &cap_buf, DMA_WORD_SIZE_8, FFT_SAMPLE_SIZE, NULL))) {
    //         return CODE_INIT_FAIL;
    // }

    // float div = adc_calc_clock_div(SAMPLE_RATE);
    // debug("setting adc clock div to %f", div);
    // hal_adc_set_clock_div(div);
    // sleep(1000, TIME_PREC_MS);

    // debug("sprectrum analyzer init complete");
    // adc_gpio_init(26 + CAPTURE_CHANNEL);

    // adc_init();
    // adc_select_input(CAPTURE_CHANNEL);

    // adc_fifo_setup(true, true, 1, false, true);
    // adc_set_clkdiv(adc_calc_clock_div(SAMPLE_RATE));
    // sleep(1000, TIME_PREC_MS);

    // dma_ch = dma_claim_unused_channel(true);
    // dma_cfg = dma_channel_get_default_config(dma_ch);
    // channel_config_set_transfer_data_size(&dma_cfg, DMA_SIZE_8);
    // channel_config_set_read_increment(&dma_cfg, false);
    // channel_config_set_write_increment(&dma_cfg, true);
    // channel_config_set_dreq(&dma_cfg, DREQ_ADC);

    // return __take_sample();
    // dma_channel_wait_for_finish_blocking(dma_ch);
}

static code_t __spectrum_analyzer_update(proc_t *proc) {
    if (dma_ch_busy(dma))
    {
        // proc->state = PROC_STATE_IDLE;
        // return CODE_SUCCESS;
        // if next sample is not ready yet, wait for it
        // dma_channel_wait_for_finish_blocking(dma_ch);
        dma_ch_await(dma, 0);
    }

    // debug("processing sample %i...", sample_num);

    proc->state = PROC_STATE_RUNNING;

    sum = 0;
    max = 0;
    min = UINT8_MAX;
    // printf("taking sample %i...\n");

    for (int i = 0; i < FFT_SAMPLE_SIZE; i++)
    {
        if (cap_buf[i] > max)
        {
            max = cap_buf[i];
        }
        if (cap_buf[i] < min)
        {
            min = cap_buf[i];
        }
        // sum += ((float)cap_buf[i]) / UINT8_MAX;
        sum += cap_buf[i];
    }

    avg = sum > 0 ? sum / FFT_SAMPLE_SIZE : 0;
    // printf("sample sum/avg/min/max: %0.2f / %0.2f / %i / %i\n", sum, avg, min, max);

    for (int i = 0; i < FFT_SAMPLE_SIZE; i++)
    {
        // float v =(float)cap_buf[i] - avg;
        // printf("converted adc sample: %i from %i to %f, avg=%f\n", i, cap_buf[i], v, avg);
        // spectrum_capture_sample(spectrum, fabsf(((float)cap_buf[i] - avg)));
        spectrum_capture_sample(&spectrum, fabsf(((float)cap_buf[i] - avg) / UINT8_MAX));
    }

    // debug("computing sample %i...", sample_num);
    sample_num++;

    // begin capturing next sample while we process this one
    try_catch(__exception, __take_sample());

    spectrum_compute(&spectrum);

    // if (dma_ch_busy(dma)) {
    //     // if next sample is not ready yet, wait for it
    //     proc->state = PROC_STATE_IDLE;
    //     dma_ch_await(dma, 0);
    // }

    // proc->state = PROC_STATE_RUNNING;

    return CODE_SUCCESS;
}

static sound_t *__gtr_get_channel(playback_source_t *src, uint8_t channel) {
    if (channel < GTR_CHANNELS)
    {
        return gtr.sounds[channel];
    }

    return NULL;
}

static void __gtr_update(playback_source_t *source, audio_player_t *player) {
    uint8_t i;

    gtr.is_idle = spectrum.is_idle;
    gtr.main_freq = spectrum.main_freqs[0].freq;

    if (gtr.is_idle && !gtr.was_idle) {
        ticks_t now = get_ticks();
        for (i = 0; i < GTR_CHANNELS; i++) {
            gtr.sounds[i]->volume.level = 0;
            gtr.sounds[i]->volume.target = 0;
            gtr.sounds[i]->end = now;
            gtr.sounds[i]->tone.volume = 0;
            gtr.sounds[i]->tone.freq = 0;
            gtr.sounds[i]->note.music_note = NULL;
            gtr.sounds[i]->note.volume = 0;
        }
        mod.led_yellow.is_active.set(&mod.led_yellow, false);
        printf("tone changed to idle\n");
    } else if (!gtr.is_idle) {
        if (gtr.main_freq != gtr.last_freq) {
            debug("tone changed to %0.2f", gtr.main_freq);
        }

        float df = clampf(spectrum_get_dynamic(&spectrum, spectrum.avg_freq, spectrum.total_power), 0.1, 1.0);
        float comp = 1.0 / (spectrum.main_freqs[0].rel_pwr);
        df = .75f;

        for (i = 0; i < GTR_CHANNELS; i++)
        {
            float target_volume = spectrum.main_freqs[i].rel_pwr * df; // * comp;
            // debug("[%i]: tv=%.3f, df=%0.3f, rp=%.3f, tp=%0.3f, comp=%0.3f",
            //     i, target_volume, df, spectrum->main_freqs[i].rel_pwr, spectrum->total_power, comp);

            if (gtr.was_idle)
            {
                mod.led_yellow.is_active.set(&mod.led_yellow, true);
                ticks_t now = get_ticks();
                gtr.sounds[i]->volume.level = target_volume;
                gtr.sounds[i]->volume.target = target_volume;
                gtr.sounds[i]->tone.volume = 1.0;
                gtr.sounds[i]->end = 0;
                gtr.sounds[i]->start = now;
                gtr.sounds[i]->note.start = now;
                gtr.sounds[i]->tone.start = now;
            }
            else
            {
                volume_set(&gtr.sounds[i]->volume, target_volume);
            }

            gtr.sounds[i]->tone.freq = spectrum.main_freqs[i].freq;
        }
    }

    gtr.last_freq = gtr.main_freq;
    gtr.was_idle = gtr.is_idle;
}

static void __init_audio_player(playback_source_t *source)
{
    if (mod.player.base.source == NULL)
    {
        debug("creating sn76489_player...");
        sn76489_player_init(&mod.player, &mod.synth, source, &sys.clk);
        rhythm_change(&mod.player.base.rhythm, 120, 4, 4);
    }
    else
    {
        debug("changing sn76489_player source...");
        audio_player_change_source(&mod.player.base, source);
    }
}

// float __pot1_ctrl(void *parent, float current, sound_t *sound) {
//     return input_adc_get_value(app_ref->board.pot1);
// }

// float __pot2_ctrl(void *parent, float current, sound_t *sound) {
//     return input_adc_get_value(app_ref->pot2);
// }

// float __pot3_ctrl(void *parent, float current, sound_t *sound) {
//     return input_adc_get_value(app_ref->pot3);
// }

code_t digihell_init()
{
    // led_init(&app.board.led_red, &app.board.base.gp22, true);
    led_init(&mod.led_yellow, board_get_pin(sys.board, 21), false);

    // __spectrum_analyzer_init(NULL);

    // input_adc_t *adc0 = board_get_adc(sys.board, 0);
    // input_adc_select(adc0);

    // while (1) {
    //     debug("adc0: %i", input_adc_read(adc0));
    //     // __spectrum_analyzer_update(NULL);
    //     sleep(100, TIME_PREC_MS);
    // }

    debug("creating gtr source");
    gtr.base.impl = &gtr;
    gtr.base.get_channel = &__gtr_get_channel;
    gtr.base.update = &__gtr_update;
    gtr.main_freq = 0;
    gtr.last_freq = 0;
    gtr.is_idle = true;
    gtr.was_idle = true;
    gtr.freqs[0] = 0;
    gtr.freqs[1] = 0;
    gtr.freqs[2] = 0;
    gtr.sounds[0] = sound_init(&gtr.sound1);
    gtr.sounds[1] = sound_init(&gtr.sound2);
    gtr.sounds[2] = sound_init(&gtr.sound3);

    debug("creating sn74595...");
    sn74595_init(&shift_reg,
                 board_get_pin(sys.board, 6),
                 board_get_pin(sys.board, 7),
                 board_get_pin(sys.board, 14),
                 NULL, NULL, 1);

    debug("creating sn76489...");
    sn76489_init(&mod.synth,
                 board_get_pin(sys.board, 17),
                 1600000,
                 board_get_pin(sys.board, 16),
                 board_get_pin(sys.board, 18),
                 board_get_pin(sys.board, 19),
                 &shift_reg,
                 NULL);
    debug("created synth with tone range: %i - %i", mod.synth.min_tone, mod.synth.max_tone);

    debug("creating analyzer proc...");
    proc_init(&mod.analyzer_proc, ANALYZER_PROC_ID, 1,
              &__spectrum_analyzer_init, &__spectrum_analyzer_update);

    debug("initializing audio_player");
    __init_audio_player(&gtr.base);

    // debug("creating chorus plugin...");
    // chorus_plugin_t *chorus = chorus_create(.15, .3, 1);
    // chorus->speed_ctrl = &__pot2_ctrl;
    // chorus->depth_ctrl = &__pot3_ctrl;
    // channel_insert_plugin(&app->player.base.mixer.channels[0], &chorus->base, 0, false);

    // autotune_plugin_t *autotune = autotune_create(&app->meta.music);
    // channel_insert_plugin(&app->player.base.mixer.master, &autotune->base, 0, false);
    // autotune->base.is_enabled = false;
    // autotune->scale = scale_std(music_key(&app->meta.music, "C"), STD_SCALE_PENTATONIC_MIN);

    // debug("starting main loop...");
    // while (is_running) {
    //     stopwatch_update(&app->clock);
    //     sn76489_player_update(&app->player);
    //     tight_loop_contents();
    // }

    // analyze_spectrum_loop();
    return CODE_SUCCESS;
}

code_t digihell_start()
{
    return proc_run_async(&mod.analyzer_proc);
}

code_t digihell_update()
{
    sn76489_player_update(&mod.player);
    return CODE_SUCCESS;
}

code_t digihell_stop()
{
    // TODO: STOP!!
    return CODE_SUCCESS;
}
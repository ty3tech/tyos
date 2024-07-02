#include "t3/modules/digihell/module.h"
// #include "hardware/dma.h"
// #include "hardware/adc.h"
#include "t3/io/pins.h"
#include "t3/math.h"
#include "t3/events.h"
#include "t3/audio/spectrum.h"
#include "t3/audio/effects.h"
#include "t3/audio/music.h"
#include "t3/io/dma.h"
#include "t3/io/irq.h"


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

static int __exception(jmp_t jmp) {
    int r = setjmp(jmp);

    if (r != 0)
    {
        debug("digihell exception caught: %i", r);
    }

    return r;
}

static code_t __take_sample() {
    return dma_ch_start(dma);
}

static code_t __spectrum_analyzer_init(proc_t *proc) {
    debug("initializing spectrum");
    if (!try_catch(__exception, spectrum_init(&spectrum, SAMPLE_RATE, 1.0f, .1f, false))) {
        return CODE_INIT_FAIL;
    }

    debug("claiming dma channel");
    if (!try_catch(__exception, board_claim_available_dma_ch(sys.board, &dma))) {
        return CODE_INIT_FAIL;
    }
    
    debug("dma channel claimed: %i", dma->channel);

    debug("initializing dma channel");
    dma->src.auto_increment = false;
    dma->dst.auto_increment = true;
    if (!try_catch(__exception, dma_ch_init(dma, DMA_PERIPH_ADC, &sys.board->adc[0].channel,
        DMA_PERIPH_RAM, &cap_buf, DMA_WORD_SIZE_8, FFT_SAMPLE_SIZE, NULL)))
    {
        return CODE_INIT_FAIL;
    }

    // it appears the clock div must happen AFTER adc input init/select... otherwise it isn't applied?
    float div = adc_calc_clock_div(SAMPLE_RATE);
    debug("setting adc clock div to %f", div);
    hal_adc_set_clock_div(div);
    sleep_time(1000, TIME_PREC_MS);

    debug("sprectrum analyzer init complete");

    try_catch(__exception, __take_sample());

    return CODE_SUCCESS;
}

static code_t __spectrum_analyzer_update(proc_t *proc) {
    if (dma_ch_busy(dma)) {
        proc->state = PROC_STATE_IDLE;
        return CODE_SUCCESS;
        // dma_ch_await(dma, 0);
    }

    // debug("processing sample %i...", sample_num);

    proc->state = PROC_STATE_RUNNING;

    sum = 0;
    max = 0;
    min = UINT8_MAX;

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

    while (spectrum_begin_capture(&spectrum) != CODE_SUCCESS) {
        // should never reach...
        sleep_time(10, TIME_PREC_MS);
    }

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

static code_t __spectrum_analyzer_dispose(proc_t *proc) {
    // TODO: free resources
}

static code_t __spectrum_analyzer_error(proc_t *proc, code_t code) {
    error(code, "unhandled error in spectrum analyzer proc");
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
        // printf("tone changed to idle\n");
    } else if (!gtr.is_idle) {
        if (gtr.main_freq != gtr.last_freq) {
            // debug("tone changed to %0.2f", gtr.main_freq);
        }

        // TODO: options for dynamic volume settings
        float df = clampf(spectrum_get_dynamic(&spectrum, spectrum.avg_freq, spectrum.total_power), 0.1, 1.0);
        float comp = 1.0 / (spectrum.main_freqs[0].rel_pwr);
        // df = .75f;

        for (i = 0; i < GTR_CHANNELS; i++)
        {
            float target_volume = spectrum.main_freqs[i].rel_pwr * df * comp;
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

void *__on_syscomm_msg_received(event_t *event, void *sender, void *args, void *state) {
    syscomm_msg_t *msg = (syscomm_msg_t*)args;
    debug("received syscomm msg type=%i", msg->type);
    return NULL;
}

code_t digihell_get_streams(stream_t **send, stream_t **recv) {
    *send = &mod.uart_comm->stream;
    *recv = &mod.uart_comm->stream;

    return CODE_SUCCESS;
}

code_t digihell_init()
{
    // led_init(&app.board.led_red, &app.board.base.gp22, true);
    led_init(&mod.led_yellow, board_claim_pin(sys.board, 21), false);

    initialize_comm();

    debug("initializing uart_comm");
    mod.uart_comm = board_get_uart(sys.board, 1);
    mod.uart_comm->tx = board_claim_pin(mod.base.sys->board, 8);
    mod.uart_comm->rx = board_claim_pin(mod.base.sys->board, 9);
    mod.uart_comm->config.cts = board_claim_pin(mod.base.sys->board, 10);
    mod.uart_comm->config.rts = board_claim_pin(mod.base.sys->board, 11);
    mod.uart_comm->config.use_rbufs = true;
    uart_init_inst(mod.uart_comm, mod.uart_comm->inst_num);
    // irq_enable(&mod.uart_comm->irq_rx);
    // irq_enable(&mod.uart_comm->irq_tx);

    ctrl_mgr_init(sys.board, false);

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
                 board_claim_pin(sys.board, 6),
                 board_claim_pin(sys.board, 7),
                 board_claim_pin(sys.board, 14),
                 NULL, NULL, 1);

    debug("creating sn76489...");
    sn76489_init(&mod.synth,
                 board_claim_pin(sys.board, 17),
                 1600000,
                 board_claim_pin(sys.board, 16),
                 board_claim_pin(sys.board, 18),
                 board_claim_pin(sys.board, 19),
                 &shift_reg,
                 NULL);
    debug("created synth with tone range: %i - %i", mod.synth.min_tone, mod.synth.max_tone);

    debug("creating analyzer proc...");
    proc_init(&mod.analyzer_proc, ANALYZER_PROC_ID, 1,
              &__spectrum_analyzer_init, &__spectrum_analyzer_update,
              &__spectrum_analyzer_dispose, &__spectrum_analyzer_error);

    debug("initializing audio_player");
    __init_audio_player(&gtr.base);
    

    pot_init(&mod.pot1, board_get_adc(sys.board, 0), 0, 1.0, NULL);

    debug("creating chorus plugin...");
    chorus_plugin_t *chorus = chorus_create(.15, .3, 1);
    // chorus->speed_ctrl = &__pot2_ctrl;
    // chorus->depth_ctrl = &__pot3_ctrl;
    channel_insert_plugin(&mod.player.base.mixer.channels[0], &chorus->base, 0, false);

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

    event_subscribe(&sys.comm.on_msg_receive, &__on_syscomm_msg_received, NULL);
    
    // debug("GPIO claims available:");
    // hw_claim_print(&sys.board->gpio_claims, false, true);

    return CODE_SUCCESS;
}

code_t digihell_enable(bool enabled) {
    if (enabled) {
        if (proc_is_running(&mod.analyzer_proc)) {
            return error(CODE_INVALID_ACTION, "analyzer proc is already running");
        } else {
            return proc_run_async(&mod.analyzer_proc);
        }
    } else {
        if (proc_is_running(&mod.analyzer_proc)) {
            return proc_stop(&mod.analyzer_proc);
        } else {
            return error(CODE_INVALID_ACTION, "analyzer proc is not running");
        }
    }
}

code_t digihell_start()
{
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
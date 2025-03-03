#include "t3/io/adc.h"
#include "t3/io/board.h"
#include "t3/core/mem.h"


#if OS_CAPS(IO_ADC)

/**** ADC FUNCTIONS ****/
static float __adc_pin_get_value(input_adc_t *self) {
    self->last_value = hal_adc_readf(self->channel);
    return self->last_value;
}

input_adc_t *input_adc_create(inst_num_t ch, adc_ctrl_t *ctrl) {
    input_adc_t *self = (input_adc_t*)mem->alloc(sizeof(input_adc_t));
    return input_adc_init(self, ch, ctrl);
}

input_adc_t *input_adc_init(input_adc_t *self, inst_num_t ch, adc_ctrl_t *ctrl) {
    self->ctrl = ctrl;
    self->channel = ch;
    self->get_value = __adc_pin_get_value;
    self->impl = NULL;

    if (ctrl == &BOARD_LOCAL->adc_ctrl) {
        hal_adc_init(ch);
    }

    return self;
}

code_t input_adc_select(input_adc_t *self) {
    return hal_adc_select(self->channel);
}

unsigned int input_adc_read(input_adc_t *self) {
    return hal_adc_read(self->channel);
}

float input_adc_get_value(input_adc_t *self) {
    return self->get_value(self);
}

void input_adc_dispose(input_adc_t **self) {
    if (self && *self) {
        hal_adc_deinit((*self)->channel);
        free(*self);
        self = NULL;
    }
}

float adc_calc_clock_div(uint32_t sample_rate) {
    // uint f_clk_adc = frequency_count_khz(CLOCKS_FC0_SRC_VALUE_CLK_ADC) * 10000;
    // return (float)f_clk_adc / sample_rate;
    return hal_adc_calc_clock_div(sample_rate);
}






/********* ADC_CTRL *********/
static float __adc_ctrl_read_channel(adc_ctrl_t *self, inst_num_t channel) {
    return hal_adc_readf(channel);
}

code_t adc_ctrl_init(adc_ctrl_t *self, adc_ctrl_config_t *config) {
    if (config == NULL) {
        config = &ADC_CTRL_CONFIG();
    }

    self->clock_div = config->clock_div;
    self->vref = config->vref;
    self->active_channel = 0;
    self->num_channels = config->num_channels;
    self->impl = config->impl;
    self->read_channel = config->read_channel ? config->read_channel : &__adc_ctrl_read_channel;
    self->channels = config->channels;

    hw_claims_init(&self->claims, 0, self->num_channels);

    if (self->channels == NULL) {
        self->channels = (input_adc_t*)mem->alloc(sizeof(input_adc_t) * self->num_channels);
        for (inst_num_t i = 0; i < self->num_channels; i++) {
            input_adc_init(&self->channels[i], i, self);
        }
    }
    
    return CODE_SUCCESS;
}

input_adc_t *adc_ctrl_get_ch(adc_ctrl_t *self, inst_num_t ch) {
    if (ch >= self->num_channels) {
        error(CODE_INDEX_OUT_OF_RANGE, "invalid channel: %u", ch);
        return NULL;
    }
    if (hw_claims_is_claimed(&self->claims, ch)) {
        error(CODE_ALREADY_CLAIMED, "channel %u is already claimed", ch);
        return NULL;
    }
    return &self->channels[ch];
}

code_t adc_ctrl_claim_ch(adc_ctrl_t *self, inst_num_t ch, input_adc_t *presult) {
    validatecsf(ch < self->num_channels, CODE_INDEX_OUT_OF_RANGE, "invalid channel: %u", ch);
    
    input_adc_t *input = adc_ctrl_get_ch(self, ch);
    if (input == NULL) {
        return CODE_ERROR;
    }
    
    if_try(hw_claims_request(&self->claims, ch)) {
        if (presult) {
            *presult = *input;
        }
        return CODE_SUCCESS;
    } else {
        return _os_code;
    }
}

code_t adc_ctrl_release_ch(adc_ctrl_t *self, inst_num_t ch) {
    validatecsf(ch < self->num_channels, CODE_INDEX_OUT_OF_RANGE, "invalid channel: %u", ch);

    return hw_claims_release(&self->claims, ch);
}

#endif

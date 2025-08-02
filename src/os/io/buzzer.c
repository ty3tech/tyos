#include "t3/io/buzzer.h"
#include "t3/io/board.h"
#include "t3/core/time.h"


#if OS_CAPS(IO_BUZZER)

static bool __buzzer_is_configured(buzzer_t *self) {
    if (self == NULL || self->pwm == NULL) {
        return false;
    }
    
    if (!pwmout_is_configured(self->pwm)) {
        return false;
    }
    
    if (self->pwm->pin == NULL) {
        return false;
    }
    
    return true;
}

static code_t __buzzer_validate_configured(buzzer_t *self) {
    if (!__buzzer_is_configured(self)) {
        return error(CODE_INVALID_STATE, "buzzer is not configured");
    }
    return CODE_SUCCESS;
}

code_t buzzer_init(buzzer_t *self, buzzer_config_t *config) {
    validatec(self != NULL, CODE_NULL_REF);
    
    if (config == NULL) {
        config = &BUZZER_CONFIG();
    }   
    
    self->pwm = config->pwm;
    self->play_timer = config->play_timer;
    self->sequence = NULL;
    self->frequency = config->frequency;

    if (self->pwm == NULL) {
        if (config->pwm_pin == NULL) {
            return error(CODE_INVALID_PARAM, "buzzer_init: pwm_pin or pwm must be provided");
        }

        try_fail(board_claim_available_pwmout(&BOARD_LOCAL, &self->pwm));
    }

    if (self->pwm == NULL) {
        return error(CODE_INVALID_PARAM, "buzzer_init: unable to claim any available pwmout");
    }

    pwmout_config_t pwm_cfg = PWMOUT_CONFIG();
    pwm_cfg.pin = config->pwm_pin;
    pwm_cfg.frequency = config->frequency;
    pwm_cfg.duty = config->duty_cycle;
    pwm_cfg.is_enabled = config->is_enabled;
    
    pwmout_result_t result;
    code_t init_result = pwmout_configure(self->pwm, &pwm_cfg, &result);

    if (FAILURE) {
        return error(init_result, "buzzer_init: failed to initialize pwmout");
    }

    // TODO: can we control volume this way?
    pwm_cfg.pin->drive.set(pwm_cfg.pin, IO_DRIVE_MAX);

    if (config->sequence != NULL) {
        buzzer_play_sequence(self, config->sequence);
    }

    return CODE_SUCCESS;
}

code_t buzzer_set_frequency(buzzer_t *self, uint32_t frequency) {
    try_fail(__buzzer_validate_configured(self));
    pwmout_set_frequency(self->pwm, frequency);
}

uint32_t buzzer_get_frequency(buzzer_t *self) {
    if (!__buzzer_is_configured(self)) {
        error(CODE_INVALID_STATE, "buzzer is not configured");
        return 0; // or some default value
    }
    return self->pwm->actual_frequency;
}

code_t buzzer_set_duty_cycle(buzzer_t *self, float duty_cycle) {
    try_fail(__buzzer_validate_configured(self));
    return pwmout_set_duty_cycle(self->pwm, duty_cycle);
}

float buzzer_get_duty_cycle(buzzer_t *self) {
    if (!__buzzer_is_configured(self)) {
        error(CODE_INVALID_STATE, "buzzer is not configured");
        return 0.0f; // or some default value
    }
    return self->pwm->duty_cycle;
}

bool buzzer_is_playing(buzzer_t *self) {
    if (!__buzzer_is_configured(self)) {
        error(CODE_INVALID_STATE, "buzzer is not configured");
        return false; // or some default value
    }
    return self->pwm->is_enabled;
}

static void __buzzer_play_callback(timed_func_t *timer) {
    buzzer_t *self = (buzzer_t *)timer->state;

    if (self == NULL || self->pwm == NULL) {
        warn("buzzer_play_callback: buzzer is not configured or disposed");
        return;
    }

    if (self->sequence != NULL) {
        self->sequence->elapsed += timer->trigger.ticks;
        self->sequence->tone_index++;

        if (self->sequence->tone_index < self->sequence->tone_count) {
            buzzer_tone_t *current_tone = &self->sequence->tones[self->sequence->tone_index];
            info("playing buzzer sequence[%d]: frequency=%u, duration=%lu",
                (int)self->sequence->tone_index, current_tone->frequency, current_tone->duration);
            self->play_timer->repeat_type = TIMED_REPEAT_DELAY;
            self->play_timer->repeat = TIMED_ARGS_TICKS(current_tone->duration);
            buzzer_set_frequency(self, current_tone->frequency);
            // buzzer_play_tone(self, current_tone);
            return;
        } else if (self->sequence->repeat_interval > 0) {
            // Reset the sequence to the first tone
            self->sequence->tone_index = 0;
            self->sequence->elapsed = 0;
            buzzer_play_sequence(self, self->sequence);
            return;
        } else {
            self->sequence = NULL;
            self->play_timer->repeat_type = TIMED_REPEAT_NONE;
            self->play_timer->repeat = TIMED_ARGS_NONE;
            // revert back to default frequency
            info("buzzer sequence completed, reverting to default frequency: %u",
                self->frequency);
            buzzer_set_frequency(self, self->frequency);
        }
    }

    try(buzzer_stop(self));
}

code_t buzzer_play(buzzer_t *self, ticks_t duration) {
    try_fail(__buzzer_validate_configured(self));

    if (buzzer_is_playing(self)) {
        // If already playing, stop it first
        warn("buzzer_play: buzzer is already playing, extending duration");

        if (duration == 0) {
            return CODE_NO_CHANGE;
        }
    } else {
        pwmout_set_enabled(self->pwm, true);
    }

    if (duration > 0) {
        if (self->play_timer == NULL) {
            warn("buzzer_play: play_timer is NULL, allocating a new one");
            self->play_timer = MALLOC(sizeof(timed_func_t));

            validate_alloc(self->play_timer);
            timed_func_init(self->play_timer, TIMED_TRIGGER_DELAY, TIMED_ARGS_TICKS(duration), 
                TIMED_REPEAT_NONE, TIMED_ARGS_NONE, __buzzer_play_callback, self);
            validates(timed_func_register(self->play_timer) != ID32_INVALID, 
                "buzzer_play: failed to register play timer");
        } else {
            self->play_timer->trigger_type = TIMED_TRIGGER_DELAY;
            self->play_timer->trigger = TIMED_ARGS_TICKS(duration);
            validates(timed_func_reregister(self->play_timer->id, self->play_timer) != ID32_INVALID, 
                "buzzer_play: failed to reregister play timer");
        }
    }
}

code_t buzzer_play_tone(buzzer_t *self, buzzer_tone_t *tone) {
    try_fail_seq(
        buzzer_set_frequency(self, tone->frequency),
        buzzer_play(self, tone->duration));

    return CODE_SUCCESS;
}

code_t buzzer_play_sequence(buzzer_t *self, buzzer_sequence_t *sequence) {
    validatec(self != NULL, CODE_NULL_REF);
    validatec(sequence != NULL, CODE_INVALID_PARAM);

    if (sequence->tone_count == 0 || sequence->tones == NULL) {
        return error(CODE_INVALID_PARAM, "buzzer_play_sequence: sequence is empty or tones are NULL");
    }

    self->sequence = sequence;
    self->sequence->elapsed = 0;
    self->sequence->tone_index = 0;

    buzzer_tone_t *current_tone = &self->sequence->tones[self->sequence->tone_index];
    
    info("playing buzzer sequence[%d]: frequency=%u, duration=%lu",
        (int)self->sequence->tone_index, current_tone->frequency, current_tone->duration);
    
    return buzzer_play_tone(self, current_tone);
}

code_t buzzer_stop(buzzer_t *self) {
    try_fail(__buzzer_validate_configured(self));

    pwmout_set_enabled(self->pwm, false);
}

void buzzer_dispose(buzzer_t *self) {
    if (self == NULL) return;

    if (self->pwm != NULL) {
        pwmout_dispose(self->pwm);
        self->pwm = NULL;
    }
}

#endif

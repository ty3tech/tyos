// https://github.com/sui77/rc-switch/blob/master/RCSwitch.cpp
// https://github.com/milaq/rpi-rf/blob/master/rpi_rf/rpi_rf.py

#include "t3/io/rf.h"
#include "t3/io/board.h"
#include "t3/core/time.h"
#include "t3/math.h"
#include "t3/core/bin.h"


#if OS_CAPS(IO_RF)


#define RF_RX_SEPARATION_LIMIT 4300

/* Format for protocol definitions:
 * {pulselength, Sync bit, "0" bit, "1" bit, invertedSignal}
 * 
 * pulselength: pulse length in microseconds, e.g. 350
 * Sync bit: {1, 31} means 1 high pulse and 31 low pulses
 *     (perceived as a 31*pulselength long pulse, total length of sync bit is
 *     32*pulselength microseconds), i.e:
 *      _
 *     | |_______________________________ (don't count the vertical bars)
 * "0" bit: waveform for a data bit of value "0", {1, 3} means 1 high pulse
 *     and 3 low pulses, total length (1+3)*pulselength, i.e:
 *      _
 *     | |___
 * "1" bit: waveform for a data bit of value "1", e.g. {3,1}:
 *      ___
 *     |   |_
 *
 * These are combined to form Tri-State bits when sending or receiving codes.
 */
static const rf_proto_t RF_PROTOS[] = {
  { 350, {  1, 31 }, {  1,  3 }, {  3,  1 }, false },    // protocol 1
  { 650, {  1, 10 }, {  1,  2 }, {  2,  1 }, false },    // protocol 2
  { 100, { 30, 71 }, {  4, 11 }, {  9,  6 }, false },    // protocol 3
  { 380, {  1,  6 }, {  1,  3 }, {  3,  1 }, false },    // protocol 4
  { 500, {  6, 14 }, {  1,  2 }, {  2,  1 }, false },    // protocol 5
  { 450, { 23,  1 }, {  1,  2 }, {  2,  1 }, true },     // protocol 6 (HT6P20B)
  { 150, {  2, 62 }, {  1,  6 }, {  6,  1 }, false },    // protocol 7 (HS2303-PT, i. e. used in AUKEY Remote)
  { 200, {  3, 130}, {  7, 16 }, {  3,  16}, false},     // protocol 8 Conrad RS-200 RX
  { 200, { 130, 7 }, {  16, 7 }, { 16,  3 }, true},      // protocol 9 Conrad RS-200 TX
  { 365, { 18,  1 }, {  3,  1 }, {  1,  3 }, true },     // protocol 10 (1ByOne Doorbell)
  { 270, { 36,  1 }, {  1,  2 }, {  2,  1 }, true },     // protocol 11 (HT12E)
  { 320, { 36,  1 }, {  1,  2 }, {  2,  1 }, true }      // protocol 12 (SM5212)
};

#define RF_NUM_PROTOS (sizeof(RF_PROTOS) / sizeof(RF_PROTOS[0]))

const rf_proto_t *rf_proto(inst_num_t proto_num) {
    return (proto_num < RF_NUM_PROTOS) ? &RF_PROTOS[proto_num] : NULL;
}


//======== RF_TX ========//
static ticks_t __tx_byte(async_alarm_t *alarm);

static ticks_t __tx_low(async_alarm_t *alarm) {
    rf_tx_t *tx = alarm->state;
    divmodu32_result_t divmod = divmodu32(tx->__bit, 8);
    const rf_wav_t *wav = NULL;
    if (tx->__bit <= 0) {
        wav = &tx->proto->sync;
    } else {
        wav = (tx->__bytes->buf[divmod.quotient] & (1 << divmod.remainder)) ? &tx->proto->one : &tx->proto->zero;
    }
    bool wav_start = !tx->proto->invert_wav;
    tx->pin->value.set(tx->pin, !wav_start);
    // debug("low %d", wav->low * tx->proto->pulse_len_us);
    tx->alarm.callback = __tx_byte;
    async_alarm_set_abs(&tx->alarm, wav->low * tx->proto->pulse_len_us);
    // return wav->low * tx->proto->pulse_len_us;
    return 0;
}

static ticks_t __tx_high(rf_tx_t *tx, const rf_wav_t *wav) {
    bool wav_start = !tx->proto->invert_wav;
    tx->pin->value.set(tx->pin, wav_start);
    // debug("high %d", wav->high * tx->proto->pulse_len_us);
    tx->alarm.callback = __tx_low;
    async_alarm_set_abs(&tx->alarm, wav->high * tx->proto->pulse_len_us);
    //return wav->high * tx->proto->pulse_len_us;
    return 0;
}

static ticks_t __tx_byte(async_alarm_t *alarm) {
    rf_tx_t *tx = (rf_tx_t *)alarm->state;

    if (tx->__bit <= 0) {
        // end of code, repeat if necessary
        if (tx->__repeat_remain > 0) {
            tx->__repeat_remain--;
            tx->__bit = tx->__bit_len;
            tx->alarm.callback = __tx_byte;
            // debug("repeating, %d remain", tx->__repeat_remain);
            __tx_byte(alarm);
            // return 10; // restart almost immediately
            return 0;
        } else {
            // end of repeats, return to idle
            // debug("tx complete");
            tx->__bit_len = 0;
            if (tx->__bytes != NULL && tx->__bytes->allocd) {
                bytes_dispose(tx->__bytes);
                tx->__bytes = NULL;
            }
            async_alarm_cancel(&tx->alarm);
            event_emit(&tx->on_send, tx, NULL);
            return 0;
        }
    }

    tx->__bit--;
    
    const rf_wav_t *wav = NULL;
    if (tx->__bit <= 0) {
        wav = &tx->proto->sync;
        // debug("sync bit");
    } else {
        divmodu32_result_t divmod = divmodu32(tx->__bit, 8);
        wav = (tx->__bytes->buf[divmod.quotient] & (1 << divmod.remainder)) ? &tx->proto->one : &tx->proto->zero;
        // debug("bit[%d] (%d-%d)", tx->__bit, divmod.quotient, divmod.remainder);
    }
    return __tx_high(tx, wav);
}

void rf_tx_init(rf_tx_t *self, io_pin_t *pin, const rf_proto_t *proto, slen_t repeat) {
    self->pin = pin;
    self->__repeat_remain = 0;
    self->__bit = 0;
    self->alarm.flags = 0;
    io_pin_config_out(pin, IO_PIN_FUNC_GPIO, IO_DRIVE_DEFAULT, true, false);
    pin->pull.set(pin, IO_PULL_DOWN);
    rf_tx_setup(self, proto, repeat);
    async_alarm_init(&self->alarm, NULL, self);
    set_flags(self->alarm.flags, ASYNC_ALARM_SLIDING_DELAY | ASYNC_ALARM_ALLOW_PAST_TIME, true);
}

void rf_tx_setup(rf_tx_t *rf_tx, const rf_proto_t *proto, slen_t repeat) {
    rf_tx->proto = proto;
    rf_tx->repeat = repeat;
}

code_t rf_tx_send_bytes(rf_tx_t *self, bytes_t *bytes, slen_t bit_len) {
    validate(self->proto != NULL);
    
    self->__repeat_remain = self->repeat;
    self->__bit = bit_len;
    self->__bit_len = bit_len;

    if (self->__bytes != NULL && self->__bytes != bytes) {
        bytes_dispose(self->__bytes);
        self->__bytes = NULL;
    }
    self->__bytes = bytes;

    __tx_byte(&self->alarm);


    // self->alarm.callback = __tx_byte;
    // if (async_alarm_set_abs(&self->alarm, 100) != CODE_SUCCESS) {
    //     __tx_byte(&self->alarm);
    // }

    // int delay = 100;
    
    // do {
    //     result = async_alarm_set_abs(&self->alarm, delay);
    //     delay *= 2;
    // } while (result == CODE_TIMING_ERROR && delay < 10000);

    return CODE_SUCCESS;

    // if (result == CODE_TIMING_ERROR) {
    //     __tx_byte(&self->alarm);
    // } else {
    //     return CODE_SUCCESS;
    // }
}

code_t rf_tx_send_code(rf_tx_t *self, unsigned long code, slen_t bit_len) {
    validate(self->proto != NULL);


    divmodu32_result_t divmod = divmodu32(bit_len, 8);
    if (self->__bytes == NULL) {
        self->__bytes = bytes_alloc(divmod.quotient + (divmod.remainder > 0));
    } else if (self->__bytes->size < bit_len) {
        try(bytes_resize(self->__bytes, bit_len));
    }

    memcpy(self->__bytes->buf, &code, divmod.quotient + (divmod.remainder > 0));

    return rf_tx_send_bytes(self, self->__bytes, bit_len);
}




//======== RF_RX ========//
void rf_rx_init(rf_rx_t *self, io_pin_t *pin, rf_wav_size_t tolerance, const rf_proto_t *force_proto) {
    self->pin = pin;
    self->tolerance = tolerance;
    self->proto = force_proto;
    self->change_count = 0;
    self->bit_len = 0;
    self->code = 0;
    self->delay = 0;
    event_init(&self->on_receive);
    memset(self->timings, 0, sizeof(self->timings));
    io_pin_config_in(pin, IO_PIN_FUNC_GPIO, IO_PULL_DOWN, true);
}

static bool __rf_rx_try_proto(rf_rx_t *self, const rf_proto_t *proto, unsigned int change_count) {
    unsigned long code = 0;
    //Assuming the longer pulse length is the pulse captured in timings[0]
    const unsigned int sync_len_pulses =  ((proto->sync.low) > (proto->sync.high)) ? (proto->sync.low) : (proto->sync.high);
    const unsigned int delay = self->timings[0] / sync_len_pulses;
    const unsigned int delay_tolerance = (delay * self->tolerance) / 100;
    
    /* For protocols that start low, the sync period looks like
     *               _________
     * _____________|         |XXXXXXXXXXXX|
     *
     * |--1st dur--|-2nd dur-|-Start data-|
     *
     * The 3rd saved duration starts the data.
     *
     * For protocols that start high, the sync period looks like
     *
     *  ______________
     * |              |____________|XXXXXXXXXXXXX|
     *
     * |-filtered out-|--1st dur--|--Start data--|
     *
     * The 2nd saved duration starts the data
     */
    const unsigned int first_data_timing = (proto->invert_wav) ? (2) : (1);

    for (unsigned int i = first_data_timing; i < change_count - 1; i += 2) {
        code <<= 1;
        if (diff32(self->timings[i], delay * proto->zero.high) < delay_tolerance &&
            diff32(self->timings[i + 1], delay * proto->zero.low) < delay_tolerance) {
            // zero
        } else if (diff32(self->timings[i], delay * proto->one.high) < delay_tolerance &&
                   diff32(self->timings[i + 1], delay * proto->one.low) < delay_tolerance) {
            // one
            code |= 1;
        } else {
            // Failed
            return false;
        }
    }

    if (change_count > 7) {    // ignore very short transmissions: no device sends them, so this must be noise
        self->code = code;
        self->bit_len = (change_count - 1) / 2;
        self->delay = delay;
        self->proto = proto;
        return true;
    }

    return false;
}

static void __rf_rx_on_interrupt(rf_rx_t *self) {
    static unsigned int change_count = 0;
    static ticks_t last_time = 0;
    static unsigned int repeat_count = 0;

    const ticks_t time = hal_get_ticks();
    const ticks_t duration = time - last_time;

    if (duration > RF_RX_SEPARATION_LIMIT) {
        // A long stretch without signal level change occurred. This could
        // be the gap between two transmission.
        if ((repeat_count == 0) || (diff32(duration, self->timings[0]) < 200)) {
            // This long signal is close in length to the long signal which
            // started the previously recorded timings; this suggests that
            // it may indeed be a a gap between two transmissions (we assume
            // here that a sender will send the signal multiple times,
            // with roughly the same gap between them).
            repeat_count++;
            if (repeat_count == 2) {
                if (self->proto != NULL) {
                    if (__rf_rx_try_proto(self, self->proto, change_count)) {
                        // receive succeeded for forced protocol
                        event_emit(&self->on_receive, self, &self->code);
                    }
                } else {
                    // try all protocols (except the first, which is just for testing
                    for(slen_t i = 1; i <= RF_NUM_PROTOS; i++) {
                        if (__rf_rx_try_proto(self, &RF_PROTOS[i], change_count)) {
                            // receive succeeded for protocol i
                            event_emit(&self->on_receive, self, &self->code);
                            break;
                        }
                    }
                }
                repeat_count = 0;
            }
        }
        change_count = 0;
    }
    
    // detect overflow
    if (change_count >= RF_MAX_CHANGES) {
        change_count = 0;
        repeat_count = 0;
    }

    self->timings[change_count++] = duration;
    debug("rx timing[%d]: %d, rpt: %d", change_count, duration, repeat_count);
    last_time = time;  
}

static void *__rf_rx_on_edge_change(event_t *event, void *sender, void *args, void *state) {
    rf_rx_t *self = state;
    __rf_rx_on_interrupt(self);
    return NULL;
}

void rf_rx_begin(rf_rx_t *self) {
    irq_t *irq = board_get_gpio_irq(self->pin->gpio->board, self->pin->pin_num);
    irq->flags = IRQ_FLAG_EDGE_RISE | IRQ_FLAG_EDGE_FALL;
    event_manager_subscribe(&irq->events, &IRQ_EVENT_EDGE_CHANGE, __rf_rx_on_edge_change, self);
    irq_enable(irq, NULL);
    debug("rf rx listening");

    // self->pin->value.set(self->pin, true);
    // self->pin->irq->handler = (irq_handler_t)__rf_rx_on_interrupt;
    // self->pin->irq->flags = IRQ_FLAG_RX;
    // self->pin->irq->enabled = true;
}

void rf_rx_end(rf_rx_t *self) {
    // TODO: implement
    // irq_t *irq = board_get_gpio_irq(self->pin->gpio->board, self->pin->pin_num);
    
}


#endif
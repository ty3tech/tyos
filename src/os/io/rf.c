// https://github.com/sui77/rc-switch/blob/master/RCSwitch.cpp
// https://github.com/milaq/rpi-rf/blob/master/rpi_rf/rpi_rf.py

#include "t3/io/rf.h"
#include "t3/io/board.h"
#include "t3/time.h"
#include "t3/math.h"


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
static void __tx_wav(rf_tx_t *tx, const rf_wav_t *wav) {
    bool wav_start = !tx->proto->invert_wav;
    
    tx->pin->value.set(tx->pin, wav_start);
    sleep_us(wav->high * tx->proto->pulse_len_us);
    tx->pin->value.set(tx->pin, !wav_start);
    sleep_us(wav->low * tx->proto->pulse_len_us);
}

static void __tx_byte(rf_tx_t *tx, byte_t b, slen_t len) {
    for (byte_t i = 0; i < len; i++) {
        __tx_wav(tx, (b & (1 << i)) ? &tx->proto->one : &tx->proto->zero);
    }
}


void rf_tx_init(rf_tx_t *self, io_pin_t *pin, const rf_proto_t *proto, slen_t repeat) {
    self->pin = pin;
    io_pin_set_function(pin->pin_num, IO_PIN_FUNC_GPIO);
    rf_tx_setup(self, proto, repeat);
}

void rf_tx_setup(rf_tx_t *rf_tx, const rf_proto_t *proto, slen_t repeat) {
    rf_tx->proto = proto;
    rf_tx->repeat = repeat;
}

code_t rf_tx_send_bytes(rf_tx_t *self, bytes_t *bytes) {
    validate(self->proto != NULL);

    for (int i = 0; i < self->repeat; i++) {
        for (byte_t i = 0; i < bytes->size; i++) {
            __tx_byte(self, bytes->buf[i], 8);
        }
        __tx_wav(self, &self->proto->sync);
    }
    return CODE_SUCCESS;
}

code_t rf_tx_send_code(rf_tx_t *self, unsigned long code, slen_t len) {
    validate(self->proto != NULL);

    for (int i = 0; i < self->repeat; i++) {
        for (slen_t i = 0; i < len; i++) {
            __tx_wav(self, (code & (1 << i)) ? &self->proto->one : &self->proto->zero);
        }
        __tx_wav(self, &self->proto->sync);
    }
    return CODE_SUCCESS;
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
        if (absdiff32(self->timings[i], delay * proto->zero.high) < delay_tolerance &&
            absdiff32(self->timings[i + 1], delay * proto->zero.low) < delay_tolerance) {
            // zero
        } else if (absdiff32(self->timings[i], delay * proto->one.high) < delay_tolerance &&
                   absdiff32(self->timings[i + 1], delay * proto->one.low) < delay_tolerance) {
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

  const ticks_t time = get_ticks();
  const ticks_t duration = time - last_time;

  if (duration > RF_RX_SEPARATION_LIMIT) {
    // A long stretch without signal level change occurred. This could
    // be the gap between two transmission.
    if ((repeat_count==0) || (absdiff32(duration, self->timings[0]) < 200)) {
      // This long signal is close in length to the long signal which
      // started the previously recorded timings; this suggests that
      // it may indeed by a a gap between two transmissions (we assume
      // here that a sender will send the signal multiple times,
      // with roughly the same gap between them).
      repeat_count++;
      if (repeat_count == 2) {
        for(slen_t i = 1; i <= RF_NUM_PROTOS; i++) {
          if (__rf_rx_try_proto(self, &RF_PROTOS[i], change_count)) {
            // receive succeeded for protocol i
            event_emit(&self->on_receive, self, &self->code);
            break;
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
  last_time = time;  
}

static void *__rf_rx_on_edge_change(event_t *event, void *sender, void *args, void *state) {
    rf_rx_t *self = state;
    __rf_rx_on_interrupt(self);
}

void rf_rx_begin(rf_rx_t *self) {
    irq_t *irq = board_get_gpio_irq(self->pin->board, self->pin->pin_num);
    irq->flags = IRQ_FLAG_EDGE_RISE | IRQ_FLAG_EDGE_FALL;
    event_manager_subscribe(&irq->events, &IRQ_EVENT_EDGE_CHANGE, __rf_rx_on_edge_change, self);
    irq_enable(irq, NULL);

    // self->pin->value.set(self->pin, true);
    // self->pin->irq->handler = (irq_handler_t)__rf_rx_on_interrupt;
    // self->pin->irq->flags = IRQ_FLAG_RX;
    // self->pin->irq->enabled = true;
}

void rf_rx_end(rf_rx_t *self) {
    irq_t *irq = board_get_gpio_irq(self->pin->board, self->pin->pin_num);
    
}
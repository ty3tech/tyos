#pragma once


#include "t3/core.h"
#include "t3/io/pins.h"
#include "t3/core/stream.h"
#include "t3/core/time.h"


#if OS_CAPS(IO_RF)


#ifdef RaspberryPi
    // PROGMEM and _P functions are for AVR based microprocessors,
    // so we must normalize these for the ARM processor:
    #define PROGMEM
    #define memcpy_P(dest, src, num) memcpy((dest), (src), (num))
#endif

#if defined(ESP8266)
    // interrupt handler and related code must be in RAM on ESP8266,
    // according to issue #46.
    #define RECEIVE_ATTR ICACHE_RAM_ATTR
    #define VAR_ISR_ATTR
#elif defined(ESP32)
    #define RECEIVE_ATTR IRAM_ATTR
    #define VAR_ISR_ATTR DRAM_ATTR
#else
    #define RECEIVE_ATTR
    #define VAR_ISR_ATTR
#endif


typedef mlen_t rf_timing_t;
typedef slen_t rf_wav_size_t;
typedef unsigned long rf_code_t;


typedef struct {
    rf_wav_size_t high;
    rf_wav_size_t low;
} rf_wav_t;



typedef struct {
    rf_timing_t pulse_len_us;
    rf_wav_t sync;
    rf_wav_t zero;
    rf_wav_t one;
    bool invert_wav;
} rf_proto_t;

// tx_proto=1, tx_pulselength=None, tx_repeat=10, tx_length=24, rx_tolerance=80

#define RF_MAX_CHANGES 67



typedef struct {
    io_pin_t *pin;
    const rf_proto_t *proto;
    slen_t repeat;
    async_alarm_t alarm;
    slen_t __repeat_remain;
    slen_t __bit;
    slen_t __bit_len;
    bytes_t *__bytes;
#if OS_CAPS(CORE_EVENTS)
    event_t on_send;
#endif
} rf_tx_t;

typedef struct {
    io_pin_t *pin;
    rf_wav_size_t tolerance;
    rf_timing_t timings[RF_MAX_CHANGES];
    rf_code_t code;
    slen_t change_count;
    slen_t bit_len;
    slen_t delay;
    const rf_proto_t *proto;
#if OS_CAPS(CORE_EVENTS)
    event_t on_receive;
#endif
} rf_rx_t;


typedef struct {
    rf_tx_t tx;
    rf_rx_t rx;
} rf_t;


const rf_proto_t *rf_proto(inst_num_t proto_num);

void rf_tx_init(rf_tx_t *rf_tx, io_pin_t *pin, const rf_proto_t *proto, slen_t repeat);
void rf_tx_setup(rf_tx_t *rf_tx, const rf_proto_t *proto, slen_t repeat);
code_t rf_tx_send_bytes(rf_tx_t *self, bytes_t *bytes, slen_t bit_len);
code_t rf_tx_send_code(rf_tx_t *self, unsigned long code, slen_t bit_len);

void rf_rx_init(rf_rx_t *self, io_pin_t *pin, rf_wav_size_t tolerance, const rf_proto_t *force_proto);
void rf_rx_begin(rf_rx_t *self);
void rf_rx_end(rf_rx_t *self);


void rf_stream_init(stream_t *stream, rf_t *rf, rf_tx_t *tx, rf_rx_t *rx);


#endif
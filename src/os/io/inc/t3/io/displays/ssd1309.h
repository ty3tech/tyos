// // https://www.waveshare.com/wiki/2.42inch_OLED_Module

// #ifndef __OLED_0IN49_H
// #define __OLED_0IN49_H		

// #include "t3/math2d.h"
// #include "t3/stream.h"
// #include "t3/io/pins.h"


// #define SSD1309_I2C_CMD				(0X00)
// #define SSD_1390_I2C_RAM			(0X40)
// #define SSD1309_I2C_ADDR		    (0X3C)


// typedef struct {
//     bounds2_t bounds;
//     void *impl;
// } display_t;

// typedef struct {
//     display_t base;
//     stream_t *stream;
//     stream_type_t stream_type;
//     io_pin_t *cs;
//     io_pin_t *dc;
//     io_pin_t *rst;
// } ssd1309_t;

// void ssd1309_init(ssd1309_t *self, stream_provider_t *wire, io_pin_t *cs, io_pin_t *dc, io_pin_t *rst, bounds2_t bounds);
// void ssd1309_clear(ssd1309_t *self);
// void ssd1309_draw_buffer(ssd1309_t *self, const byte_t *screen_buf);

// #endif  
	 

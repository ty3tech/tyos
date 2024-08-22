// // https://www.waveshare.com/wiki/2.42inch_OLED_Module

// #include "t3/io/displays/ssd1309.h"
// #include "t3/core.h"
// #include "t3/time.h"


// static byte_t __reverse_byte(byte_t temp) {
//     temp = ((temp & 0x55) << 1) | ((temp & 0xaa) >> 1);
//     temp = ((temp & 0x33) << 2) | ((temp & 0xcc) >> 2);
//     temp = ((temp & 0x0f) << 4) | ((temp & 0xf0) >> 4);
//     return temp;
// }

// static void __dc(ssd1309_t *self, bool value) {
//     self->dc->value.set(self->dc, value);
// }

// static void __cmd_mode(ssd1309_t *self) {
//     __dc(self, 0);
// }

// static void __data_mode(ssd1309_t *self) {
//     __dc(self, 1);
// }

// static void __cs(ssd1309_t *self, bool value) {
//     self->cs->value.set(self->cs, value);
// }

// static void __rst(ssd1309_t *self, bool value) {
//     self->rst->value.set(self->rst, value);
// }

// static void __reset(ssd1309_t *self) {
//     __rst(self, 1);
//     sleep_time(100, TIME_PREC_MS);
//     __rst(self, 0);
//     sleep_time(100, TIME_PREC_MS);
//     __rst(self, 1);
//     sleep_time(100, TIME_PREC_MS);
// }

// static void __write_byte(ssd1309_t *self, bool is_data, byte_t data) {
//     if (self->stream_type == STREAM_TYPE_SPI) {
//         __dc(self, is_data);
//         __cs(self, 0);
//         self->stream->write_byte(self->stream, &data);
//         __cs(self, 1);
//     }
//     else if (self->stream_type == STREAM_TYPE_I2C) {
//         self->stream->write_byte(self->stream, &data);
//         // TODO: I2C addressing
//         // I2C_Write_Byte(IIC_RAM,data);
//     }
// }

// static void __write_cmd(ssd1309_t *self, byte_t data) {
//     // TODO: I2C addressing
//     // I2C_Write_Byte(IIC_CMD,Reg);
//     __write_byte(self, false, data);
// }

// static void __write_data(ssd1309_t *self, byte_t data) {
//     // TODO: I2C addressing
//     // I2C_Write_Byte(IIC_RAM,data);
//     __write_byte(self, true, data);
// }

// /*******************************************************************************
// function:
//             Common register initialization
// *******************************************************************************/
// static void __init_reg(ssd1309_t *self) {
//     __write_cmd(self, 0xAE); /*display off*/

//     __write_cmd(self, 0x00); /*set lower column address*/
//     __write_cmd(self, 0x12); /*set higher column address*/

//     __write_cmd(self, 0x00); /*set display start line*/

//     __write_cmd(self, 0xB0); /*set page address*/


//     __write_cmd(self, 0x81); /*contract control*/
//     __write_cmd(self, 0x4f); /*128*/

//     __write_cmd(self, 0xA0); /*set segment remap*/

//     __write_cmd(self, 0xA6); /*normal / reverse*/

//     __write_cmd(self, 0xA8); /*multiplex ratio*/
//     __write_cmd(self, 0x1F); /*duty = 1/32*/


//     __write_cmd(self, 0xC8); /*Com scan direction*/

//     __write_cmd(self, 0xD3); /*set display offset*/
//     __write_cmd(self, 0x00);

//     __write_cmd(self, 0x20);
//     __write_cmd(self, 0x01); /*set Vertical Addressing Mode*/

//     __write_cmd(self, 0xD5); /*set osc division*/
//     __write_cmd(self, 0x80);

//     __write_cmd(self, 0xD9); /*set pre-charge period*/
//     __write_cmd(self, 0xf1);

//     __write_cmd(self, 0xDA); /*set COM pins*/
//     __write_cmd(self, 0x12);

//     __write_cmd(self, 0xdb); /*set vcomh*/
//     __write_cmd(self, 0x40);

//     __write_cmd(self, 0x8d); /*set charge pump enable*/
//     __write_cmd(self, 0x14);

//     __write_cmd(self, 0xAF); /*display ON*/
// }

// /********************************************************************************
// function:
//             initialization
// ********************************************************************************/
// void ssd1309_init(ssd1309_t *self, stream_provider_t *wire, io_pin_t *cs, io_pin_t *dc, io_pin_t *rst, bounds2_t bounds) {
//     self->stream = wire->get_stream(wire);
//     self->stream_type = wire->stream_type;
//     self->cs = cs;
//     self->dc = dc;
//     self->rst = rst;
//     self->base.bounds = bounds;
//     self->base.impl = self;

//     if (self->stream_type == STREAM_TYPE_SPI) {
//         __reset(self);
//     }

//     __init_reg(self);
// }

// /********************************************************************************
// function:
//             Clear screen
// ********************************************************************************/
// void ssd1309_clear(ssd1309_t *self) {
//     int i;
//     __write_cmd(self, 0x22);
//     __write_cmd(self, 0x00);
//     __write_cmd(self, 0x03);
//     __write_cmd(self, 0x21);
//     __write_cmd(self, 0x20);
//     __write_cmd(self, 0x5f);

//     for (i = 0; i < 256; i++) {
//         __write_data(self, 0XFF);
//     }
// }


// /********************************************************************************
// function:
//     Update all memory to OLED
// ********************************************************************************/
// void ssd1309_draw_buffer(ssd1309_t *self, const byte_t *screen_buf) {
//     byte_t temp;
//     int i;
//     __write_cmd(self, 0x22);
//     __write_cmd(self, 0x00);
//     __write_cmd(self, 0x03);
//     __write_cmd(self, 0x21);
//     __write_cmd(self, 0x20);
//     __write_cmd(self, 0x5f);
//     for (i = 0; i < 256; i++) {
//         temp = screen_buf[i];
//         temp = __reverse_byte(temp); // reverse the buffer
//         __write_data(self, temp);
//     }
// }
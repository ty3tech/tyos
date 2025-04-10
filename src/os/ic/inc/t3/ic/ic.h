#pragma once


typedef enum {
    IC_TYPE_AUDIO,
    IC_TYPE_CLK,
    IC_TYPE_DISPLAY,
    IC_TYPE_IO,
    IC_TYPE_VOLTAGE,
} ic_type_t;

typedef enum {
    IC_AUDIO_SN76489,

    IC_CLK_NE555,
    
    IC_DISPLAY_SSD1306,
    IC_DISPLAY_SSD1309,
    IC_DISPLAY_SSD1351,
    IC_DISPLAY_ST7735,
    IC_DISPLAY_ST7789v2,
    
    IC_IO_MCP32xx,
    IC_IO_MCP3208,
    IC_IO_SNx4,
    IC_IO_SNx4595,
    IC_IO_SNx4165,
    
    IC_VOLTAGE_INA219,
} ic_t;
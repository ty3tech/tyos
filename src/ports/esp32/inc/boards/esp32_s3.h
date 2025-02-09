#pragma once


#define HAL_SPI_IS_RESERVED(_inst_num) (_inst_num < 2)


#define HAL_SPI_IS_IO_MUX(_inst_num) \
    (_inst_num == 2 ? 1 : \
    (_inst_num == 3 ? 0 : 0))

#define HAL_SPI_GET_SPI_CLK_DEF(_inst_num) \
    (_inst_num == 2 ? 36 : \
    (_inst_num == 3 ? 66 : -1))

#define HAL_SPI_GET_SPI_MISO_DEF(_inst_num) \
    (_inst_num == 2 ? 37 : \
    (_inst_num == 3 ? 67 : -1))

#define HAL_SPI_GET_SPI_MOSI_DEF(_inst_num) \
    (_inst_num == 2 ? 35 : \
    (_inst_num == 3 ? 68 : -1))

#define HAL_SPI_GET_SPI_CS_COUNT(_inst_num) \
    (_inst_num == 2 ? 6 : \
    (_inst_num == 3 ? 3 : -1))

#define HAL_SPI_GET_SPI_CS_DEF(_inst_num) \
    (_inst_num == 2 ? 34 : \
    (_inst_num == 3 ? 71 : -1))

#define HAL_SPI_QUAD_SUPPORT(_inst_num) \
    (_inst_num == 2 ? 1 : \
    (_inst_num == 3 ? 1 : 0))

#define HAL_SPI_OCTAL_SUPPORT(_inst_num) \
    (_inst_num == 2 ? 1 : \
    (_inst_num == 3 ? 0 : 0))

#define HAL_SPI_GET_QSPI_IO_DEF(_inst_num) \
    (_inst_num == 2 ? { 35, 37, 38, 33 } : \
    (_inst_num == 3 ? { 68, 67, 70, 69 } : -1))

#define HAL_SPI_GET_OSPI_IO_DEF(_inst_num) \
    (_inst_num == 2 ? { 35, 37, 38, 33, 10, 11, 12, 13 } : NULL)

#define HAL_SPI_GET_SPI_MASK_DEF(_inst_num) \
    (_inst_num == 2 ? 14 : -1)


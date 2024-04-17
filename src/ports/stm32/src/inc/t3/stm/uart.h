#pragma once

#include "t3/stm/core.h"
#include "t3/hal/uart.h"


extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart2;
extern UART_HandleTypeDef huart3;

void HAL_UART_MspInit(UART_HandleTypeDef *huart);
#include "t3/hal/core.h"
#include "t3/io/pins.h"
#include "t3/io/board.h"
// #include "t3/io/uart.h"
#include "t3/stm/board.h"
#include "t3/stm/core.h"
#include "t3/stm/gpio.h"
#include "t3/time.h"
#include "t3/log.h"
// #include "t3/hal/uart.h"
#include <stdlib.h>
#include <stdio.h>
#include <stddef.h>


// uart_t uart1;
stm_board_t board;
stopwatch_t sysclk;
volatile uint i = 0;



// void stm_time_init()
// {
//     RCC_OscInitTypeDef RCC_OscInitStruct = {0};
//     RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
//     RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

//     /** Initializes the RCC Oscillators according to the specified parameters
//      * in the RCC_OscInitTypeDef structure.
//      */
//     RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
//     RCC_OscInitStruct.HSIState = RCC_HSI_ON;
//     RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
//     RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
//     if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
//     {
//         Error_Handler();
//     }

//     /** Initializes the CPU, AHB and APB buses clocks
//      */
//     RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
//     RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
//     RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
//     RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
//     RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

//     if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
//     {
//         Error_Handler();
//     }
//     PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
//     PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV2;
//     if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
//     {
//         Error_Handler();
//     }
// }


void twiddle_thumbs() {
    volatile int asd = 0;
}

int main(void) {
    // stopwatch_init(&sysclk, TIME_PREC_US, true);
    // log_init(false, &sysclk, NULL);
    
    // t3_hal_uart_init(&uart1, 2, STREAM_CAPS_READ | STREAM_CAPS_WRITE);
    // printf("initializing board");
    
    stm_board_init(&board);
    io_pin_t *pin1 = &board.gpio1.pins[0];
    io_pin_t *pin2 = &board.gpio2.pins[12];

    pin1->output_mode(pin1, true, true);
    pin2->output_mode(pin2, true, true);

    // HAL_Init();

    // stm_time_init();
    // hal_sys_init();

    while (i < 0xffffffff) {
        printf("hello stm !!%i!!", i++);
        io_pin_toggle(pin1);
        io_pin_toggle(pin2);

        while (i < 100000) {
            i++;
            twiddle_thumbs();
        }
    }

    return 0;
}
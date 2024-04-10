#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#define HAL_TICKS_PER_SEC 1000

/* Includes ------------------------------------------------------------------*/
#include <sys/stat.h>
#include <stdlib.h>
#include <errno.h>
#include <stdio.h>
#include <signal.h>
#include <time.h>
#include <sys/time.h>
#include <sys/times.h>

#ifdef STM32F730R
    #include "stm32f7xx_hal.h"
    #include "t3/stm/boards/stm32f730r.h"
#elif defined STM32F103C
    #include "stm32f1xx_hal.h"
    #define BOARD_INC "t3/stm/boards/stm32f103c.h"
#else
    #error "no valid board defined"
#endif


void stm_time_init();
void Error_Handler(void);

void NMI_Handler(void);
void HardFault_Handler(void);
void MemManage_Handler(void);
void BusFault_Handler(void);
void UsageFault_Handler(void);
void SVC_Handler(void);
void DebugMon_Handler(void);
void PendSV_Handler(void);
void SysTick_Handler(void);
void DMA1_Stream5_IRQHandler(void);
void DMA2_Stream0_IRQHandler(void);

#ifdef __cplusplus
}
#endif


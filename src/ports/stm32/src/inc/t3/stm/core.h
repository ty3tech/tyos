#pragma once

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "t3/stm/types.h"
// #include <sys/stat.h>
// #include <stdlib.h>
// #include <errno.h>
// #include <stdio.h>
// #include <signal.h>
// #include <time.h>
// #include <sys/time.h>
// #include <sys/times.h>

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


void fatal_error(char *msg, ...);
void SystemClock_Config(void);
void NMI_Handler(void);
void HardFault_Handler(void);
void MemManage_Handler(void);
void BusFault_Handler(void);
void UsageFault_Handler(void);
void SVC_Handler(void);
void DebugMon_Handler(void);
void PendSV_Handler(void);
void RCC_IRQHandler(void);
void SVC_Handler(void);

#ifdef __cplusplus
}
#endif


typedef struct {
    bool DIVBYZERO;
    bool UNALIGNED;
    bool NOCP;
    bool INVPC;
    bool INVSTATE;
    bool UNDEFINSTR;
} UFSR_t;

typedef struct {
    bool BFARVALID;
    bool LSPERR;
    bool STKERR;
    bool UNSTKERR;
    bool IMPRECISERR;
    bool PRECISERR;
    bool IBUSERR;
} BFSR_t;


typedef struct {
    bool MMARVALID;
    bool MLSPERR;
    bool MSTKERR;
    bool MUNSTKERR;
    bool DACCVIOL;
    bool IACCVIOL; 
} MMFSR_t;


typedef struct {
    UFSR_t UFSR;
    BFSR_t BFSR;
    MMFSR_t MMFSR;
} CFSR_t;


typedef struct {
    bool DEBUGEVT;
    bool FORCED;
    bool VECTTBL;
} HFSR_t;

// only exists for cortex-m7
// typedef struct {
//     volatile unsigned long *IMPDEF;
// } ABFSR_t;

typedef struct {
    unsigned char INTID;
} AFSR_t;


typedef struct {
    bool EXTERNAL;
    bool VCATCH;
    bool DWTTRAP;
    bool BKPT;
    bool HALTED;
} DFSR_t;


typedef struct {
    volatile unsigned long ADDRESS;
    // volatile unsigned long *VALUE;
} MMFAR_t;

typedef struct {
    volatile unsigned long ADDRESS;
    // volatile unsigned long *VALUE;
} BFAR_t;

typedef struct { // write-only
    unsigned char INTID;
} STIR_t;

typedef struct {
    CFSR_t CFSR;
    HFSR_t HFSR;
    MMFAR_t MMFAR;
    DFSR_t DFSR;
    BFAR_t BFAR;
    AFSR_t AFSR;
} fault_t;

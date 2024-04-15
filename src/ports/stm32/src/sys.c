#include "t3/time.h"
#include "t3/stm/core.h"
#include "t3/stm/gpio.h"

void hal_sys_init() {
    HAL_Init();

    time_init();
    SystemCoreClockUpdate();

    stm_gpio_init();

    __enable_irq();
}


void HAL_MspInit(void)
{
    __HAL_RCC_AFIO_CLK_ENABLE();
    __HAL_RCC_PWR_CLK_ENABLE();

    HAL_NVIC_SetPriority(RCC_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(RCC_IRQn);

    // __HAL_AFIO_REMAP_SWJ_NOJTAG();
}


// static void MX_GPIO_Init(void)
// {
//   GPIO_InitTypeDef GPIO_InitStruct = {0};

//   __HAL_RCC_GPIOB_CLK_ENABLE();
//   __HAL_RCC_GPIOA_CLK_ENABLE();

//   /*Configure GPIO pin Output Level */
//   HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_RESET);

//   /*Configure GPIO pin : PB12 */
//   GPIO_InitStruct.Pin = GPIO_PIN_12;
//   GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
//   GPIO_InitStruct.Pull = GPIO_NOPULL;
//   GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
//   HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

// /* USER CODE BEGIN MX_GPIO_Init_2 */
// /* USER CODE END MX_GPIO_Init_2 */
// }




void __fatal_error(int err_code) {
    while (1) {
        puts((char*)err_code);
    }
}

void fatal_error(char *msg, ...) {
    puts(msg);
    __fatal_error(8);
}

void unknown_irq(int irq_code) {
    puts((char*)irq_code);
}

void Error_Handler(void)
{
    __fatal_error(1);
}

#ifdef  USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
    __fatal_error(2);
}
#endif

void NMI_Handler(void)
{
    __fatal_error(3);
}

// void HardFault_Handler(void)
// {
//     __fatal_error(4);
// }

void MemManage_Handler(void)
{
    __fatal_error(5);
}

void BusFault_Handler(void)
{
    __fatal_error(6);
}

void UsageFault_Handler(void)
{
    __fatal_error(7);
}

void SVC_Handler(void)
{
    // unknown_irq(1);
}

void DebugMon_Handler(void)
{
    // unknown_irq(2);
}

void PendSV_Handler(void)
{
    // unknown_irq(3);
}

void RCC_IRQHandler(void)
{
    // unknown_irq(4);
}

void PVD_IRQHandler(void)
{
    // unknown_irq(5);
    // HAL_PWR_PVD_IRQHandler();
}

void FLASH_IRQHandler(void)
{
    // unknown_irq(6);
    // HAL_FLASH_IRQHandler();
}



static fault_t parse_fault(
    volatile unsigned long _CFSR,
    volatile unsigned long _HFSR,
    volatile unsigned long _DFSR,
    volatile unsigned long _AFSR,
    volatile unsigned long _BFAR,
    volatile unsigned long _MMAR) {
    fault_t fault = {
        .CFSR = {
            .UFSR = {
                .DIVBYZERO = (_CFSR & (1 << (16 + 9))) > 0,
                .UNALIGNED = (_CFSR & (1 << (16 + 8))) > 0,
                .NOCP = (_CFSR & (1 << (16 + 3))) > 0,
                .INVPC = (_CFSR & (1 << (16 + 2))) > 0,
                .INVSTATE = (_CFSR & (1 << (16 + 1))) > 0,
                .UNDEFINSTR = (_CFSR & (1 << (16 + 0))) > 0,
            },
            .BFSR = {
                .BFARVALID = (_CFSR & (1 << (8 + 7))) > 0,
                .LSPERR = (_CFSR & (1 << (8 + 5))) > 0,
                .STKERR = (_CFSR & (1 << (8 + 4))) > 0,
                .UNSTKERR = (_CFSR & (1 << (8 + 3))) > 0,
                .IMPRECISERR = (_CFSR & (1 << (8 + 2))) > 0,
                .PRECISERR = (_CFSR & (1 << (8 + 1))) > 0,
                .IBUSERR = (_CFSR & (1 << (8 + 0))) > 0,
            },
            .MMFSR = {
                .MMARVALID = (_CFSR & (1 << 7)) > 0,
                .MLSPERR = (_CFSR & (1 << 5)) > 0,
                .MSTKERR = (_CFSR & (1 << 4)) > 0,
                .MUNSTKERR = (_CFSR & (1 << 3)) > 0,
                .DACCVIOL = (_CFSR & (1 << 1)) > 0,
                .IACCVIOL = (_CFSR & (1 << 0)) > 0,
            }
        },
        .HFSR = {
            .DEBUGEVT = (_HFSR & (1 << 31)) > 0,
            .FORCED = (_HFSR & (1 << 30)) > 0,
            .VECTTBL = (_HFSR & (1 << 1)) > 0,
        },
        .DFSR = {
            .EXTERNAL = (_DFSR & (1 << 4)) > 0,
            .VCATCH = (_DFSR & (1 << 3)) > 0,
            .DWTTRAP = (_DFSR & (1 << 2)) > 0,
            .BKPT = (_DFSR & (1 << 1)) > 0,
            .HALTED = (_DFSR & (1 << 0)) > 0,
        },
        .AFSR = {
            .INTID = (unsigned char)(_AFSR & 0xf),
        },
        .MMFAR = {
            .ADDRESS = _MMAR
        },
        .BFAR = {
            .ADDRESS = _BFAR
        }
        // ABFSR for cortex-m7
    };

    return fault;
}


/**
 * This is called from the HardFaultHandler with a pointer the Fault stack
 * as the parameter. We can then read the values from the stack and place them
 * into local variables for ease of reading.
 * We then read the various Fault Status and Address Registers to help decode
 * cause of the fault.
 * The function ends with a BKPT instruction to force control back into the debugger
 */
#pragma GCC diagnostic ignored "-Wunused-but-set-variable"
void McuHardFault_HandlerC(uint32_t *hardfault_args)
{
  /*lint -save  -e550 Symbol not accessed. */
  static volatile unsigned long stacked_r0;
  static volatile unsigned long stacked_r1;
  static volatile unsigned long stacked_r2;
  static volatile unsigned long stacked_r3;
  static volatile unsigned long stacked_r12;
  static volatile unsigned long stacked_lr;
  static volatile unsigned long stacked_pc;
  static volatile unsigned long stacked_psr;
  static volatile unsigned long _CFSR;
  static volatile unsigned long _HFSR;
  static volatile unsigned long _DFSR;
  static volatile unsigned long _AFSR;
  static volatile unsigned long _BFAR;
  static volatile unsigned long _MMAR;
  stacked_r0 = ((unsigned long)hardfault_args[0]);          /* http://www.asciiworld.com/-Smiley,20-.html                                   */
  stacked_r1 = ((unsigned long)hardfault_args[1]);          /*                         oooo$$$$$$$$$$$$oooo                                 */
  stacked_r2 = ((unsigned long)hardfault_args[2]);          /*                      oo$$$$$$$$$$$$$$$$$$$$$$$$o                             */
  stacked_r3 = ((unsigned long)hardfault_args[3]);          /*                    oo$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$o         o$   $$ o$      */
  stacked_r12 = ((unsigned long)hardfault_args[4]);         /*    o $ oo        o$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$o       $$ $$ $$o$     */
  stacked_lr = ((unsigned long)hardfault_args[5]);          /* oo $ $ "$      o$$$$$$$$$    $$$$$$$$$$$$$    $$$$$$$$$o       $$$o$$o$      */
  stacked_pc = ((unsigned long)hardfault_args[6]);          /* "$$$$$$o$     o$$$$$$$$$      $$$$$$$$$$$      $$$$$$$$$$o    $$$$$$$$       */
  stacked_psr = ((unsigned long)hardfault_args[7]);         /*   $$$$$$$    $$$$$$$$$$$      $$$$$$$$$$$      $$$$$$$$$$$$$$$$$$$$$$$       */


  // starting pg 182
                                                            /*   $$$$$$$$$$$$$$$$$$$$$$$    $$$$$$$$$$$$$    $$$$$$$$$$$$$$  """$$$         */
  /* Configurable Fault Status Register */                  /*    "$$$""""$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$     "$$$        */
  /* Consists of MMSR, BFSR and UFSR */                     /*     $$$   o$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$     "$$$o      */
  _CFSR = (*((volatile unsigned long *)(0xE000ED28)));      /*    o$$"   $$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$       $$$o     */
                                                            /*    $$$    $$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$" "$$$$$$ooooo$$$$o   */
  /* Hard Fault Status Register */                          /*   o$$$oooo$$$$$  $$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$   o$$$$$$$$$$$$$$$$$  */
  _HFSR = (*((volatile unsigned long *)(0xE000ED2C)));      /*   $$$$$$$$"$$$$   $$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$     $$$$""""""""        */
                                                            /*  """"       $$$$    "$$$$$$$$$$$$$$$$$$$$$$$$$$$$"      o$$$                 */
  /* Debug Fault Status Register */                         /*             "$$$o     """$$$$$$$$$$$$$$$$$$"$$"         $$$                  */
  _DFSR = (*((volatile unsigned long *)(0xE000ED30)));      /*               $$$o          "$$""$$$$$$""""           o$$$                   */
                                                            /*                $$$$o                                o$$$"                    */
  /* Auxiliary Fault Status Register */                     /*                 "$$$$o      o$$$$$$o"$$$$o        o$$$$                      */
  _AFSR = (*((volatile unsigned long *)(0xE000ED3C)));      /*                   "$$$$$oo     ""$$$$o$$$$$o   o$$$$""                       */
                                                            /*                      ""$$$$$oooo  "$$$o$$$$$$$$$"""                          */
                                                            /*                         ""$$$$$$$oo $$$$$$$$$$                               */
  /* Read the Fault Address Registers. */                   /*                                 """"$$$$$$$$$$$                              */
  /* These may not contain valid values. */                 /*                                     $$$$$$$$$$$$                             */
  /* Check BFARVALID/MMARVALID to see */                    /*                                      $$$$$$$$$$"                             */
  /* if they are valid values */                            /*                                       "$$$""                                 */
  /* MemManage Fault Address Register */
  _MMAR = (*((volatile unsigned long *)(0xE000ED34)));
  /* Bus Fault Address Register */
  _BFAR = (*((volatile unsigned long *)(0xE000ED38)));

    //pg 169
    //_ICSR = (*((volatile unsigned long *)(0xE000ED04)));

  fault_t fault = parse_fault(_CFSR, _HFSR, _DFSR, _AFSR, _BFAR, _MMAR);
 
#if 0 /* experimental, seems not to work properly with GDB in KDS V3.2.0 */
#ifdef __GNUC__ /* might improve stack, see https://www.element14.com/community/message/199113/l/gdb-assisted-debugging-of-hard-faults#199113 */
  __asm volatile (
      "tst lr,#4     \n" /* check which stack pointer we are using */
      "ite eq        \n"
      "mrseq r0, msp \n" /* use MSP */
      "mrsne r0, psp \n" /* use PSP */
      "mov sp, r0    \n" /* set stack pointer so GDB shows proper stack frame */
  );
#endif
#endif
  __asm("BKPT #0\n") ; /* cause the debugger to stop */
  /*lint -restore */
}
 
/*
** ===================================================================
**     Method      :  HardFaultHandler (component HardFault)
**
**     Description :
**         Hard Fault Handler
**     Parameters  : None
**     Returns     : Nothing
** ===================================================================
*/
#pragma GCC diagnostic ignored "-Wunused-but-set-variable"
// __attribute__((naked))
// #if McuLib_CONFIG_SDK_VERSION_USED==McuLib_CONFIG_SDK_RPI_PICO
// void isr_hardfault(void)
// #elif McuLib_CONFIG_SDK_VERSION_USED != McuLib_CONFIG_SDK_PROCESSOR_EXPERT
// void HardFault_Handler(void)
// #else
// void McuHardFault_HardFaultHandler(void)
// #endif
void HardFault_Handler()
{
  __asm volatile (
    ".syntax unified              \n"  /* needed for the 'adds r1,#2' below */
    " movs r0,#4                  \n"  /* load bit mask into R0 */
    " mov r1, lr                  \n"  /* load link register into R1 */
    " tst r0, r1                  \n"  /* compare with bitmask */
    " beq _MSP                    \n"  /* if bitmask is set: stack pointer is in PSP. Otherwise in MSP */
    " mrs r0, psp                 \n"  /* otherwise: stack pointer is in PSP */
    " b _GetPC                    \n"  /* go to part which loads the PC */
  "_MSP:                          \n"  /* stack pointer is in MSP register */
    " mrs r0, msp                 \n"  /* load stack pointer into R0 */
  "_GetPC:                        \n"  /* find out where the hard fault happened */
    " ldr r1,[r0,#24]             \n"  /* load program counter into R1. R1 contains address of the next instruction where the hard fault happened */
#if McuHardFault_CONFIG_SETTING_SEMIHOSTING
  /* The following code checks if the hard fault is caused by a semihosting BKPT instruction which is "BKPT 0xAB" (opcode: 0xBEAB)
     The idea is taken from the MCUXpresso IDE/SDK code, so credits and kudos to the MCUXpresso IDE team! */
    " ldrh r2,[r1]                \n"  /* load opcode causing the fault */
    " ldr r3,=0xBEAB              \n"  /* load constant 0xBEAB (BKPT 0xAB) into R3" */
    " cmp r2,r3                   \n"  /* is it the BKPT 0xAB? */
    " beq _SemihostReturn         \n"  /* if yes, return from semihosting */
    " b McuHardFault_HandlerC   \n"  /* if no, dump the register values and halt the system */
  "_SemihostReturn:               \n"  /* returning from semihosting fault */
    " adds r1,#2                  \n"  /* r1 points to the semihosting BKPT instruction. Adjust the PC to skip it (2 bytes) */
    " str r1,[r0,#24]             \n"  /* store back the adjusted PC value to the interrupt stack frame */
    " movs r1,#32                 \n"  /* need to pass back a return value to emulate a successful semihosting operation. 32 is an arbitrary value */
    " str r1,[r0,#0]              \n"  /* store the return value on the stack frame */
    " bx lr                       \n"  /* return from the exception handler back to the application */
#else
    " b McuHardFault_HandlerC   \n"  /* decode more information. R0 contains pointer to stack frame */
#endif
  );
}


// void hard_fault_handler( uint32_t *pulFaultStackAddress )
// {
//     /* These are volatile to try and prevent the compiler/linker optimising them
//     away as the variables never actually get used.  If the debugger won't show the
//     values of the variables, make them global my moving their declaration outside
//     of this function. */
//     volatile uint32_t r0;
//     volatile uint32_t r1;
//     volatile uint32_t r2;
//     volatile uint32_t r3;
//     volatile uint32_t r12;
//     volatile uint32_t lr; /* Link register. */
//     volatile uint32_t pc; /* Program counter. */
//     volatile uint32_t psr;/* Program status register. */

//     r0 = pulFaultStackAddress[ 0 ];
//     r1 = pulFaultStackAddress[ 1 ];
//     r2 = pulFaultStackAddress[ 2 ];
//     r3 = pulFaultStackAddress[ 3 ];

//     r12 = pulFaultStackAddress[ 4 ];
//     lr = pulFaultStackAddress[ 5 ];
//     pc = pulFaultStackAddress[ 6 ];
//     psr = pulFaultStackAddress[ 7 ];

//     /* When the following line is hit, the variables contain the register values. */
//     for( ;; );
// }



// From Joseph Yiu, minor edits by FVH
// hard fault handler in C,
// with stack frame location as input parameter
// called from HardFault_Handler in file xxx.s
// void hard_fault_handler (unsigned int * hardfault_args)
// {
//   unsigned int stacked_r0;
//   unsigned int stacked_r1;
//   unsigned int stacked_r2;
//   unsigned int stacked_r3;
//   unsigned int stacked_r12;
//   unsigned int stacked_lr;
//   unsigned int stacked_pc;
//   unsigned int stacked_psr;

//   stacked_r0 = ((unsigned long) hardfault_args[0]);
//   stacked_r1 = ((unsigned long) hardfault_args[1]);
//   stacked_r2 = ((unsigned long) hardfault_args[2]);
//   stacked_r3 = ((unsigned long) hardfault_args[3]);

//   stacked_r12 = ((unsigned long) hardfault_args[4]);
//   stacked_lr = ((unsigned long) hardfault_args[5]);
//   stacked_pc = ((unsigned long) hardfault_args[6]);
//   stacked_psr = ((unsigned long) hardfault_args[7]);

//   printf ("\n\n[Hard fault handler - all numbers in hex]\n");
//   printf ("R0 = %x\n", stacked_r0);
//   printf ("R1 = %x\n", stacked_r1);
//   printf ("R2 = %x\n", stacked_r2);
//   printf ("R3 = %x\n", stacked_r3);
//   printf ("R12 = %x\n", stacked_r12);
//   printf ("LR [R14] = %x  subroutine call return address\n", stacked_lr);
//   printf ("PC [R15] = %x  program counter\n", stacked_pc);
//   printf ("PSR = %x\n", stacked_psr);
//   printf ("BFAR = %lx\n", (*((volatile unsigned long *)(0xE000ED38))));
//   printf ("CFSR = %lx\n", (*((volatile unsigned long *)(0xE000ED28))));
//   printf ("HFSR = %lx\n", (*((volatile unsigned long *)(0xE000ED2C))));
//   printf ("DFSR = %lx\n", (*((volatile unsigned long *)(0xE000ED30))));
//   printf ("AFSR = %lx\n", (*((volatile unsigned long *)(0xE000ED3C))));
//   printf ("SCB_SHCSR = %lx\n", SCB->SHCSR);
  
//   while (1);
// }
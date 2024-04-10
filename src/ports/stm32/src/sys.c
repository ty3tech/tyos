#include "t3/stm/core.h"
#include "t3/stm/gpio.h"
#include "t3/log.h"



void HAL_MspInit(void)
{
    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_RCC_SYSCFG_CLK_ENABLE();

    /* System interrupt init*/
    //  __HAL_AFIO_REMAP_SWJ_DISABLE();
}

void hal_sys_init() {
    SystemInit();
    HAL_Init();
    stm_time_init();
    stm_gpio_init();
}




// /**
//   * @brief  This function is executed in case of error occurrence.
//   * @retval None
//   */
void Error_Handler(void)
{
//   __disable_irq();
//   while (1)
//   {
//         error(-1, "stm_error_handler");
//   }
}

// #ifdef  USE_FULL_ASSERT
// /**
//   * @brief  Reports the name of the source file and the source line number
//   *         where the assert_param error has occurred.
//   * @param  file: pointer to the source file name
//   * @param  line: assert_param error line source number
//   * @retval None
//   */
// void assert_failed(uint8_t *file, uint32_t line)
// {
//         error(-2, "assert_failed");
// }
// #endif /* USE_FULL_ASSERT */




// /******************************************************************************/
// /*           Cortex-M7 Processor Interruption and Exception Handlers          */
// /******************************************************************************/
// /**
//  * @brief This function handles Non maskable interrupt.
//  */
// void NMI_Handler(void)
// {
//     while (1)
//     {
//         error(-3, "NMI_Handler");
//     }
// }

// /**
//  * @brief This function handles Hard fault interrupt.
//  */
void HardFault_Handler(void)
{
    while (1)
    {
        error(-4, "HardFault_Handler");
    }
}

// /**
//  * @brief This function handles Memory management fault.
//  */
// void MemManage_Handler(void)
// {
//     while (1)
//     {
//         error(-5, "MemManage_Handler");
//         // TODO: raise error/reset/blink/etc??
//     }
// }

// /**
//  * @brief This function handles Pre-fetch fault, memory access fault.
//  */
// void BusFault_Handler(void)
// {
//     while (1)
//     {
//         error(-6, "BusFault_Handler");
//         // TODO: raise error/reset/blink/etc??
//     }
// }

// /**
//  * @brief This function handles Undefined instruction or illegal state.
//  */
// void UsageFault_Handler(void)
// {
//     while (1)
//     {
//         error(-7, "UsageFault_Handler");
//         // TODO: raise error/reset/blink/etc??
//     }
// }

// /**
//  * @brief This function handles System service call via SWI instruction.
//  */
// void SVC_Handler(void)
// {
//     info("SVC_Handler");
// }

// /**
//  * @brief This function handles Debug monitor.
//  */
// void DebugMon_Handler(void)
// {
//     info("DebugMon_Handler");
//         // TODO: raise error/reset/blink/etc??
// }

// /**
//  * @brief This function handles Pendable request for system service.
//  */
// void PendSV_Handler(void)
// {
//     info("PendSV_Handler");
//     // TODO: what's this for
// }

// /**
//  * @brief This function handles System tick timer.
//  */
// void SysTick_Handler(void)
// {
//     HAL_IncTick();
// }



// // TODO: move to irq file?
// /******************************************************************************/
// /* STM32F7xx Peripheral Interrupt Handlers                                    */
// /* Add here the Interrupt Handlers for the used peripherals.                  */
// /* For the available peripheral interrupt handler names,                      */
// /* please refer to the startup file (startup_stm32f7xx.s).                    */
// /******************************************************************************/

// // /**
// //  * @brief This function handles DMA1 stream5 global interrupt.
// //  */
// // void DMA1_Stream5_IRQHandler(void)
// // {
// //     HAL_DMA_IRQHandler(&hdma_dac1);
// // }

// // /**
// //  * @brief This function handles DMA2 stream0 global interrupt.
// //  */
// // void DMA2_Stream0_IRQHandler(void)
// // {
// //     HAL_DMA_IRQHandler(&hdma_adc3);
// // }



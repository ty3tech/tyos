#include "t3/hal/core.h"
#include "t3/hal/io.h"
#include "t3/time.h"
#include "t3/io/pins.h"
#include "stm32f1xx_hal.h"
#include "t3/stm/gpio.h"

#include <stdio.h>



// static void MX_GPIO_Init(void)
// {
//   GPIO_InitTypeDef GPIO_InitStruct = {0};

//   // __HAL_RCC_GPIOB_CLK_ENABLE();
//   // __HAL_RCC_GPIOA_CLK_ENABLE();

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

static io_pin_t b12;

int main(void)
{
  hal_sys_init();

  // MX_GPIO_Init();


  io_pin_init(&b12, NULL, 27, true);
  // stm_gpio_result_t result = stm_gpio_get(b12.pin_num);
  GPIO_PinState state = GPIO_PIN_RESET;
  // hal_io_pin_init(&b12);
  bool is_on = false;

  while (1)
  {
      sleep(100, TIME_PREC_MS);

      io_pin_set_value(&b12, is_on);

      is_on = !is_on;


      // HAL_Delay(500);

      // if (state == GPIO_PIN_SET) {
      //   state = GPIO_PIN_RESET;
      // } else {
      //   state = GPIO_PIN_SET;
      // }

      // HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, state);
  }
}




// void fatal_error(char *desc) {
//     while (1) {
//         printf(desc);
//     }
// }

// void unknown_irq(char *name) {
//     while (1) {
//         printf(name);
//     }
// }

// void Error_Handler(void)
// {
//     fatal_error("Error_Handler");
// }

// #ifdef  USE_FULL_ASSERT
// void assert_failed(uint8_t *file, uint32_t line)
// {
//     fatal_error("assert_failed");
// }
// #endif


// void NMI_Handler(void)
// {
//     fatal_error("NMI_Handler");
// }

// /**
//   * @brief This function handles Hard fault interrupt.
//   */
// void HardFault_Handler(void)
// {
//     fatal_error("HardFault_Handler");
// }

// /**
//   * @brief This function handles Memory management fault.
//   */
// void MemManage_Handler(void)
// {
//     fatal_error("MemManage_Handler");
// }

// /**
//   * @brief This function handles Prefetch fault, memory access fault.
//   */
// void BusFault_Handler(void)
// {
//     fatal_error("BusFault_Handler");
// }

// /**
//   * @brief This function handles Undefined instruction or illegal state.
//   */
// void UsageFault_Handler(void)
// {
//     fatal_error("UsageFault_Handler");
// }

// /**
//   * @brief This function handles System service call via SWI instruction.
//   */
// void SVC_Handler(void)
// {
//     unknown_irq("SVC_Handler");
// }

// /**
//   * @brief This function handles Debug monitor.
//   */
// void DebugMon_Handler(void)
// {
//     unknown_irq("DebugMon_Handler");
// }

// /**
//   * @brief This function handles Pendable request for system service.
//   */
// void PendSV_Handler(void)
// {
//     unknown_irq("PendSV_Handler");
// }


// /******************************************************************************/
// /* STM32F1xx Peripheral Interrupt Handlers                                    */
// /* Add here the Interrupt Handlers for the used peripherals.                  */
// /* For the available peripheral interrupt handler names,                      */
// /* please refer to the startup file (startup_stm32f1xx.s).                    */
// /******************************************************************************/

// /**
//   * @brief This function handles RCC global interrupt.
//   */
// void RCC_IRQHandler(void)
// {
//     unknown_irq("RCC_IRQHandler");
// }

// /* USER CODE BEGIN 1 */

// /* USER CODE END 1 */


// /**
//   * @brief This function handles PVD interrupt through EXTI line 16.
//   */
// void PVD_IRQHandler(void)
// {
//   /* USER CODE BEGIN PVD_IRQn 0 */

//   /* USER CODE END PVD_IRQn 0 */
//   HAL_PWR_PVD_IRQHandler();
//   /* USER CODE BEGIN PVD_IRQn 1 */

//   /* USER CODE END PVD_IRQn 1 */
// }

// /**
//   * @brief This function handles Flash global interrupt.
//   */
// void FLASH_IRQHandler(void)
// {
//   /* USER CODE BEGIN FLASH_IRQn 0 */

//   /* USER CODE END FLASH_IRQn 0 */
//   HAL_FLASH_IRQHandler();
//   /* USER CODE BEGIN FLASH_IRQn 1 */

//   /* USER CODE END FLASH_IRQn 1 */
// }

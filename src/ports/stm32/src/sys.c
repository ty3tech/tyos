#include "t3/time.h"
#include "t3/stm/core.h"
#include "t3/stm/gpio.h"

void hal_sys_init() {
    HAL_Init();

    time_init();
    // SystemCoreClockUpdate();

    stm_gpio_init();

    __enable_irq();
}


void HAL_MspInit(void)
{
    __HAL_RCC_AFIO_CLK_ENABLE();
    __HAL_RCC_PWR_CLK_ENABLE();

    HAL_NVIC_SetPriority(RCC_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(RCC_IRQn);

    __HAL_AFIO_REMAP_SWJ_NOJTAG();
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


void fatal_error(char *desc) {
    while (1) {
        printf(desc);
    }
}

void unknown_irq(char *name) {
    while (1) {
        printf(name);
    }
}

void Error_Handler(void)
{
    fatal_error("Error_Handler");
}

#ifdef  USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
    fatal_error("assert_failed");
}
#endif

void NMI_Handler(void)
{
    fatal_error("NMI_Handler");
}

void HardFault_Handler(void)
{
    fatal_error("HardFault_Handler");
}

void MemManage_Handler(void)
{
    fatal_error("MemManage_Handler");
}

void BusFault_Handler(void)
{
    fatal_error("BusFault_Handler");
}

void UsageFault_Handler(void)
{
    fatal_error("UsageFault_Handler");
}

void SVC_Handler(void)
{
    unknown_irq("SVC_Handler");
}

void DebugMon_Handler(void)
{
    unknown_irq("DebugMon_Handler");
}

void PendSV_Handler(void)
{
    unknown_irq("PendSV_Handler");
}

void RCC_IRQHandler(void)
{
    unknown_irq("RCC_IRQHandler");
}

void PVD_IRQHandler(void)
{
  HAL_PWR_PVD_IRQHandler();
}

void FLASH_IRQHandler(void)
{
  HAL_FLASH_IRQHandler();
}

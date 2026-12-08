/**
 * @file    stm32f1xx_hal_msp.c
 * @brief   HAL 全局 MSP 初始化。
 */
#include "main.h"

/**
 * @brief 启用 AFIO/PWR，并只保留 SWD 下载调试，释放 PB3/PB4 给软件 I2C。
 */
void HAL_MspInit(void)
{
    __HAL_RCC_AFIO_CLK_ENABLE();
    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_AFIO_REMAP_SWJ_NOJTAG();
}

/**
 * @file    stm32f1xx_it.c
 * @brief   Cortex-M3 异常及板级外设中断入口。
 */
#include "main.h"
#include "stm32f1xx_it.h"
#include "usart.h"

/**
 * @brief 不可屏蔽中断；仅保留死循环，便于调试时发现异常。
 */
void NMI_Handler(void)
{
    while (1)
    {
        __NOP();
    }
}

/** @brief 硬件异常入口。 */
void HardFault_Handler(void)
{
    while (1)
    {
        __NOP();
    }
}

/** @brief 存储器管理异常入口。 */
void MemManage_Handler(void)
{
    while (1)
    {
        __NOP();
    }
}

/** @brief 总线异常入口。 */
void BusFault_Handler(void)
{
    while (1)
    {
        __NOP();
    }
}

/** @brief 用法异常入口。 */
void UsageFault_Handler(void)
{
    while (1)
    {
        __NOP();
    }
}

/** @brief Cortex-M3 系统服务调用入口。 */
void SVC_Handler(void)
{
}

/** @brief 调试监视器入口。 */
void DebugMon_Handler(void)
{
}

/** @brief PendSV 入口。 */
void PendSV_Handler(void)
{
}

/**
 * @brief 1 ms SysTick 中断，为 HAL 延时和超时提供节拍。
 */
void SysTick_Handler(void)
{
    HAL_IncTick();
}

/**
 * @brief EXTI5 外部中断入口，转交 HAL GPIO 回调处理 IMU 数据就绪。
 */
void EXTI9_5_IRQHandler(void)
{
    HAL_GPIO_EXTI_IRQHandler(IMU_INT_PIN);
}

/**
 * @brief USART3 中断入口，转交 HAL UART 接收状态机。
 */
void USART3_IRQHandler(void)
{
    HAL_UART_IRQHandler(&huart3);
}

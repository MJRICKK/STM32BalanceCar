/**
 * @file    bluetooth.c
 * @brief   解析参考资料中的蓝牙 APP 指令。
 *
 * 0x00 刹车，0x05 前进，0x01 后退，0x03 右转，0x07 左转。
 */
#include "bluetooth.h"
#include "balance.h"
#include "usart.h"
#include <string.h>

static uint8_t bluetooth_rx_byte;

/**
 * @brief 启动 USART3 单字节中断接收。
 */
void BLUETOOTH_Init(void)
{
    (void)HAL_UART_Receive_IT(&huart3, &bluetooth_rx_byte, 1U);
}

/**
 * @brief 把一个原始指令转换成四路运动标志，并重新挂接收。
 */
static void bluetooth_apply_command(uint8_t command)
{
    switch (command)
    {
        case 0x05U:
            g_fore = 1U; g_back = 0U; g_left = 0U; g_right = 0U;
            break;
        case 0x01U:
            g_fore = 0U; g_back = 1U; g_left = 0U; g_right = 0U;
            break;
        case 0x03U:
            g_fore = 0U; g_back = 0U; g_left = 0U; g_right = 1U;
            break;
        case 0x07U:
            g_fore = 0U; g_back = 0U; g_left = 1U; g_right = 0U;
            break;
        case 0x00U:
        default:
            g_fore = 0U; g_back = 0U; g_left = 0U; g_right = 0U;
            break;
    }
}

/**
 * @brief HAL UART 接收完成回调：解析命令并重新启动一字节接收。
 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART3)
    {
        bluetooth_apply_command(bluetooth_rx_byte);
        (void)HAL_UART_Receive_IT(&huart3, &bluetooth_rx_byte, 1U);
    }
}

/**
 * @brief 通过 USART3 阻塞发送一个字节。
 */
void BLUETOOTH_SendByte(uint8_t data)
{
    (void)HAL_UART_Transmit(&huart3, &data, 1U, HAL_MAX_DELAY);
}

/**
 * @brief 通过 USART3 阻塞发送字符串。
 */
void BLUETOOTH_SendString(const char *text)
{
    if (text != NULL)
    {
        (void)HAL_UART_Transmit(&huart3, (uint8_t *)text,
                                (uint16_t)strlen(text), HAL_MAX_DELAY);
    }
}

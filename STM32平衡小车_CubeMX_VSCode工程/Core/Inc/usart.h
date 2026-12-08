/**
 * @file    usart.h
 * @brief   蓝牙串口 USART3 接口。
 */
#ifndef __USART_H
#define __USART_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

extern UART_HandleTypeDef huart3;

/** 初始化 PB10/PB11 上的 USART3：9600 bps、8N1。 */
void MX_USART3_UART_Init(void);

#ifdef __cplusplus
}
#endif

#endif

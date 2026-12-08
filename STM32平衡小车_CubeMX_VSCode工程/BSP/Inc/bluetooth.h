/**
 * @file    bluetooth.h
 * @brief   USART3 蓝牙单字节命令接口。
 */
#ifndef BLUETOOTH_H
#define BLUETOOTH_H

#include "main.h"

/** 启动一字节中断接收。 */
void BLUETOOTH_Init(void);
/** 发送一个字节并等待发送完成。 */
void BLUETOOTH_SendByte(uint8_t data);
/** 发送以 '\0' 结尾的字符串。 */
void BLUETOOTH_SendString(const char *text);

#endif

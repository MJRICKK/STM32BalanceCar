/**
 * @file    i2c.h
 * @brief   OLED 使用的硬件 I2C1 接口。
 */
#ifndef __I2C_H
#define __I2C_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

extern I2C_HandleTypeDef hi2c1;

/** 初始化 PB8/PB9 重映射的 I2C1，100 kHz，用于 SSD1306 OLED。 */
void MX_I2C1_Init(void);

#ifdef __cplusplus
}
#endif

#endif

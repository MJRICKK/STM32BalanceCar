/**
 * @file    gpio.h
 * @brief   GPIO 初始化接口。
 */
#ifndef __GPIO_H
#define __GPIO_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

/** 配置电机方向、超声波、IMU 中断和软件 I2C 所用 GPIO。 */
void MX_GPIO_Init(void);

#ifdef __cplusplus
}
#endif

#endif

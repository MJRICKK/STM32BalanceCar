/**
 * @file    main.h
 * @brief   平衡小车的公共板级定义。
 */
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32f1xx_hal.h"

/** IMU 数据就绪中断输入：PB5，下降沿有效。 */
#define IMU_INT_PIN             GPIO_PIN_5

/** HC-SR04 的 TRIG/ECHO 引脚。 */
#define ULTRASONIC_TRIG_PIN     GPIO_PIN_3
#define ULTRASONIC_ECHO_PIN     GPIO_PIN_2

/** 板级初始化失败的兜底入口，可在调试器中暂停后定位。 */
void Error_Handler(void);

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */

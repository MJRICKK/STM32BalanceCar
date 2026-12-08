/**
 * @file    tim.h
 * @brief   定时器初始化接口。
 */
#ifndef __TIM_H
#define __TIM_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

extern TIM_HandleTypeDef htim1;
extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim3;
extern TIM_HandleTypeDef htim4;

/** TIM1：PA8/PA11 两路 10 kHz 电机 PWM。 */
void MX_TIM1_Init(void);
/** TIM2：PA0/PA1 左轮正交编码器。 */
void MX_TIM2_Init(void);
/** TIM3：1 MHz、16 位自由计数，用作 HC-SR04 回波计时器。 */
void MX_TIM3_Init(void);
/** TIM4：PB6/PB7 右轮正交编码器。 */
void MX_TIM4_Init(void);

/** 把定时器通道复用到 GPIO，CubeMX 在初始化末尾调用。 */
void HAL_TIM_MspPostInit(TIM_HandleTypeDef *htim);

#ifdef __cplusplus
}
#endif

#endif

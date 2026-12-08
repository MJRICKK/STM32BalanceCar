/**
 * @file    motor.h
 * @brief   双路 H 桥方向与 PWM 输出接口。
 */
#ifndef MOTOR_H
#define MOTOR_H

#include "main.h"
#include "balance_config.h"

extern int g_motor_left;
extern int g_motor_right;

/** 把左右电机有符号 PWM 写入方向和 TIM1 比较寄存器。 */
void Motor_Load(int motor_left, int motor_right);
/** 把两个电机输出同时限制到当前车型的 PWM 上限。 */
void Motor_Limit(int *motor_left, int *motor_right);
/** 倾角超过 60 度时立即停机并请求清空速度积分。 */
void Motor_SafetyStop(float target_angle, float measured_angle);
/** 请求速度环在下个周期清空积分。 */
void BALANCE_RequestIntegratorReset(void);

#endif

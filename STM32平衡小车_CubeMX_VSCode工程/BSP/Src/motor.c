/**
 * @file    motor.c
 * @brief   双电机方向控制、PWM 限幅与倾倒保护。
 */
#include "motor.h"
#include "tim.h"

int g_motor_left;
int g_motor_right;

/**
 * @brief 求整数绝对值，保持原工程不依赖标准库的实现。
 */
static int motor_abs(int value)
{
    return (value > 0) ? value : -value;
}

/**
 * @brief 加载左右电机输出。
 *
 * 左电机方向为 PB14/PB15、PWM 为 TIM1_CH1/PA8；
 * 右电机方向为 PB13/PB12、PWM 为 TIM1_CH4/PA11。
 */
void Motor_Load(int motor_left, int motor_right)
{
    if (motor_left < 0)
    {
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_15, GPIO_PIN_SET);
    }
    else
    {
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_14, GPIO_PIN_SET);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_15, GPIO_PIN_RESET);
    }
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, motor_abs(motor_left));

    if (motor_right < 0)
    {
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_13, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_SET);
    }
    else
    {
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_13, GPIO_PIN_SET);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_12, GPIO_PIN_RESET);
    }
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_4, motor_abs(motor_right));
}

/**
 * @brief 将左右电机 PWM 同时限制到 -PWM_LIMIT..+PWM_LIMIT。
 */
void Motor_Limit(int *motor_left, int *motor_right)
{
    if (*motor_left > BALANCE_PWM_LIMIT)
    {
        *motor_left = BALANCE_PWM_LIMIT;
    }
    if (*motor_left < -BALANCE_PWM_LIMIT)
    {
        *motor_left = -BALANCE_PWM_LIMIT;
    }
    if (*motor_right > BALANCE_PWM_LIMIT)
    {
        *motor_right = BALANCE_PWM_LIMIT;
    }
    if (*motor_right < -BALANCE_PWM_LIMIT)
    {
        *motor_right = -BALANCE_PWM_LIMIT;
    }
}

/**
 * @brief 姿态偏差超过 60 度时停机，并清除速度积分。
 */
void Motor_SafetyStop(float target_angle, float measured_angle)
{
    if (motor_abs((int)(measured_angle - target_angle)) > 60)
    {
        Motor_Load(0, 0);
        BALANCE_RequestIntegratorReset();
    }
}

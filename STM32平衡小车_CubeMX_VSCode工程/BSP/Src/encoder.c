/**
 * @file    encoder.c
 * @brief   编码器增量读取。
 */
#include "encoder.h"

/**
 * @brief 读取 16 位硬件计数并立即清零，得到本控制周期的速度增量。
 */
int Read_Speed(TIM_HandleTypeDef *htim)
{
    int count = (int)(int16_t)__HAL_TIM_GET_COUNTER(htim);
    __HAL_TIM_SET_COUNTER(htim, 0U);
    return count;
}

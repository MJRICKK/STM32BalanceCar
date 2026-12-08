/**
 * @file    encoder.h
 * @brief   编码器增量读取接口。
 */
#ifndef ENCODER_H
#define ENCODER_H

#include "main.h"

/**
 * @brief 读取并清零一个编码器定时器。
 * @param htim TIM2 或 TIM4。
 * @return 有符号 16 位计数增量；方向由 A/B 相序决定。
 */
int Read_Speed(TIM_HandleTypeDef *htim);

#endif

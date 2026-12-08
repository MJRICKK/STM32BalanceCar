/**
 * @file    ultrasonic.h
 * @brief   HC-SR04 阻塞式三次平均测距接口。
 */
#ifndef ULTRASONIC_H
#define ULTRASONIC_H

#include "main.h"

/** 初始化微秒延时器并保证 TIM3 停止。 */
void ULTRASONIC_Init(void);

/**
 * @brief 连续测量多次并返回厘米平均值。
 * @param samples 原工程固定为 3。
 * @return 平均距离，单位 cm。
 */
int ULTRASONIC_MeasureBlockingAverage(uint8_t samples);

#endif

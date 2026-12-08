/**
 * @file    balance.h
 * @brief   姿态、编码器、速度环、直立环和转向环的应用接口。
 */
#ifndef BALANCE_H
#define BALANCE_H

#include "main.h"
#include "balance_config.h"
#include "inv_mpu.h"
#include "mpu6050.h"

/** 启动 PWM、编码器、超声波计时器和闭环状态机。 */
void BALANCE_Init(void);

/** 在一次 MPU6050 DMP 数据就绪事件中执行完整控制周期。 */
void BALANCE_ControlCycle(void);

/** 读取 OLED 使用的俯仰角滤波值。 */
float BALANCE_GetPitch(void);
/** 读取一周期内左轮编码器增量。 */
int BALANCE_GetEncoderLeft(void);
/** 读取一周期内右轮编码器增量。 */
int BALANCE_GetEncoderRight(void);

/** 直立环 PD 控制器。 */
int Vertical(float target_angle, float measured_angle, float gyro_y);
/** 速度环 PI 控制器。 */
int Velocity(int target_speed, int encoder_left, int encoder_right);
/** 转向环，综合偏航角速度阻尼与蓝牙目标转向量。 */
int Turn(float gyro_z, float target_turn);

/* 供蓝牙解析模块和超声波模块共享的车辆状态。 */
extern volatile float g_pitch;
extern volatile float g_roll;
extern volatile float g_yaw;
extern volatile int g_encoder_left;
extern volatile int g_encoder_right;
extern volatile int g_ultrasonic_distance_cm;
extern volatile uint8_t g_fore;
extern volatile uint8_t g_back;
extern volatile uint8_t g_left;
extern volatile uint8_t g_right;

#endif

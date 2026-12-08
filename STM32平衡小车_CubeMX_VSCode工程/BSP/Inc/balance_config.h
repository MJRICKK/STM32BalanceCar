/**
 * @file    balance_config.h
 * @brief   370/520 两种原始工程参数的集中配置。
 *
 * 两套驱动引脚完全相同，主要差异为电机方向、PID 极性、PWM 限幅、
 * 速度上限、传感器超时和 OLED 速度显示方式。
 */
#ifndef BALANCE_CONFIG_H
#define BALANCE_CONFIG_H

/* 不通过 CMake 编译时默认使用 370；CMake 可传 -DCAR_VARIANT=520。 */
#ifndef CAR_VARIANT
#define CAR_VARIANT 370
#endif

#if (CAR_VARIANT != 370) && (CAR_VARIANT != 520)
#error "CAR_VARIANT must be 370 or 520"
#endif

#if CAR_VARIANT == 520

#define BALANCE_PWM_LIMIT             7200
#define BALANCE_VERTICAL_KP          (-400.0f)
#define BALANCE_VERTICAL_KD          (-1.92f)
#define BALANCE_VELOCITY_KP          (-0.44f)
#define BALANCE_VELOCITY_KI          (-0.0022f)
#define BALANCE_SPEED_LIMIT           40.0f
#define BALANCE_TURN_LIMIT            100.0f
#define BALANCE_INTEGRAL_LIMIT        20000
#define BALANCE_TURN_DAMP_SIGN        (1.0f)
#define BALANCE_ULTRASONIC_TIMEOUT_US 40000U
#define BALANCE_ULTRASONIC_MAX_CM     300
#define BALANCE_ULTRASONIC_RETRY_US   20U

#else

#define BALANCE_PWM_LIMIT             5000
#define BALANCE_VERTICAL_KP           250.0f
#define BALANCE_VERTICAL_KD           0.6f
#define BALANCE_VELOCITY_KP           0.65f
#define BALANCE_VELOCITY_KI           0.00325f
#define BALANCE_SPEED_LIMIT           15.0f
#define BALANCE_TURN_LIMIT            80.0f
#define BALANCE_INTEGRAL_LIMIT        10000
#define BALANCE_TURN_DAMP_SIGN        (-1.0f)
#define BALANCE_ULTRASONIC_TIMEOUT_US 30000U
#define BALANCE_ULTRASONIC_MAX_CM     400
#define BALANCE_ULTRASONIC_RETRY_US   1U

#endif

#define BALANCE_CONTROL_PERIOD_MS      10U
#define BALANCE_SAFETY_ANGLE_DEG       60.0f

#endif

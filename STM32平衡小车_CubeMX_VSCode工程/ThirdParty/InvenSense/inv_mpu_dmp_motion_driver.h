/*
 $License:
    Copyright (C) 2011-2012 InvenSense Corporation, All Rights Reserved.
    See included License.txt for License information.
 $
 */
/**
 *  @addtogroup  DRIVERS Sensor Driver Layer
 *  @brief       Hardware drivers to communicate with sensors via I2C.
 *
 *  @{
 *      @file       inv_mpu_dmp_motion_driver.h
 *      @brief      DMP image and interface functions.
 *      @details    All functions are preceded by the dmp_ prefix to
 *                  differentiate among MPL and general driver function calls.
 */
#ifndef _INV_MPU_DMP_MOTION_DRIVER_H_
#define _INV_MPU_DMP_MOTION_DRIVER_H_

#define TAP_X               (0x01)
#define TAP_Y               (0x02)
#define TAP_Z               (0x04)
#define TAP_XYZ             (0x07)

#define TAP_X_UP            (0x01)
#define TAP_X_DOWN          (0x02)
#define TAP_Y_UP            (0x03)
#define TAP_Y_DOWN          (0x04)
#define TAP_Z_UP            (0x05)
#define TAP_Z_DOWN          (0x06)

#define ANDROID_ORIENT_PORTRAIT             (0x00)
#define ANDROID_ORIENT_LANDSCAPE            (0x01)
#define ANDROID_ORIENT_REVERSE_PORTRAIT     (0x02)
#define ANDROID_ORIENT_REVERSE_LANDSCAPE    (0x03)

#define DMP_INT_GESTURE     (0x01)
#define DMP_INT_CONTINUOUS  (0x02)

#define DMP_FEATURE_TAP             (0x001)
#define DMP_FEATURE_ANDROID_ORIENT  (0x002)
#define DMP_FEATURE_LP_QUAT         (0x004)
#define DMP_FEATURE_PEDOMETER       (0x008)
#define DMP_FEATURE_6X_LP_QUAT      (0x010)
#define DMP_FEATURE_GYRO_CAL        (0x020)
#define DMP_FEATURE_SEND_RAW_ACCEL  (0x040)
#define DMP_FEATURE_SEND_RAW_GYRO   (0x080)
#define DMP_FEATURE_SEND_CAL_GYRO   (0x100)

#define INV_WXYZ_QUAT       (0x100)

/* Set up functions. */
/** @brief 中文说明：写入 InvenSense 6.x DMP 固件镜像。 */
int dmp_load_motion_driver_firmware(void);
/** @brief 中文说明：设置 DMP 输出到 FIFO 的频率。 */
int dmp_set_fifo_rate(unsigned short rate);
/** @brief 中文说明：读取当前 DMP FIFO 输出频率。 */
int dmp_get_fifo_rate(unsigned short *rate);
/** @brief 中文说明：按功能掩码打开四元数、校准、手势等 DMP 功能。 */
int dmp_enable_feature(unsigned short mask);
/** @brief 中文说明：读取当前 DMP 功能掩码。 */
int dmp_get_enabled_features(unsigned short *mask);
/** @brief 中文说明：设置 DMP 连续或手势触发中断模式。 */
int dmp_set_interrupt_mode(unsigned char mode);
/** @brief 中文说明：设置 DMP 输出坐标系与安装方向。 */
int dmp_set_orientation(unsigned short orient);
/** @brief 中文说明：向 DMP 写入 Q16.16 陀螺仪三轴零偏。 */
int dmp_set_gyro_bias(long *bias);
/** @brief 中文说明：向 DMP 写入 Q16.16 加速度计三轴零偏。 */
int dmp_set_accel_bias(long *bias);

/* Tap functions. */
/** @brief 中文说明：注册 DMP 敲击事件回调。 */
int dmp_register_tap_cb(void (*func)(unsigned char, unsigned char));
/** @brief 中文说明：设置指定轴的敲击识别阈值。 */
int dmp_set_tap_thresh(unsigned char axis, unsigned short thresh);
/** @brief 中文说明：设置参与 DMP 敲击识别的轴。 */
int dmp_set_tap_axes(unsigned char axis);
/** @brief 中文说明：设置判定连续敲击所需次数。 */
int dmp_set_tap_count(unsigned char min_taps);
/** @brief 中文说明：设置单次敲击的最短间隔。 */
int dmp_set_tap_time(unsigned short time);
/** @brief 中文说明：设置多次敲击识别的时间窗口。 */
int dmp_set_tap_time_multi(unsigned short time);
/** @brief 中文说明：设置甩动抑制阈值。 */
int dmp_set_shake_reject_thresh(long sf, unsigned short thresh);
/** @brief 中文说明：设置甩动抑制持续时间。 */
int dmp_set_shake_reject_time(unsigned short time);
/** @brief 中文说明：设置甩动抑制后的超时时间。 */
int dmp_set_shake_reject_timeout(unsigned short time);

/* Android orientation functions. */
/** @brief 中文说明：注册 DMP Android 方向事件回调。 */
int dmp_register_android_orient_cb(void (*func)(unsigned char));

/* LP quaternion functions. */
/** @brief 中文说明：打开或关闭 DMP 低功耗四元数输出。 */
int dmp_enable_lp_quat(unsigned char enable);
/** @brief 中文说明：打开或关闭 DMP 6 轴低功耗四元数输出。 */
int dmp_enable_6x_lp_quat(unsigned char enable);

/* Pedometer functions. */
/** @brief 中文说明：读取 DMP 硬件计步器步数。 */
int dmp_get_pedometer_step_count(unsigned long *count);
/** @brief 中文说明：设置 DMP 硬件计步器步数。 */
int dmp_set_pedometer_step_count(unsigned long count);
/** @brief 中文说明：读取 DMP 硬件计步器的行走时间。 */
int dmp_get_pedometer_walk_time(unsigned long *time);
/** @brief 中文说明：设置 DMP 硬件计步器的行走时间。 */
int dmp_set_pedometer_walk_time(unsigned long time);

/* DMP gyro calibration functions. */
/** @brief 中文说明：打开或关闭 DMP 陀螺仪自动校准。 */
int dmp_enable_gyro_cal(unsigned char enable);

/* Read function. This function should be called whenever the MPU interrupt is
 * detected.
 */
int dmp_read_fifo(short *gyro, short *accel, long *quat,
    unsigned long *timestamp, short *sensors, unsigned char *more);

#endif  /* #ifndef _INV_MPU_DMP_MOTION_DRIVER_H_ */


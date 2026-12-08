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
 *      @file       inv_mpu.h
 *      @brief      An I2C-based driver for Invensense gyroscopes.
 *      @details    This driver currently works for the following devices:
 *                  MPU6050
 *                  MPU6500
 *                  MPU9150 (or MPU6050 w/ AK8975 on the auxiliary bus)
 *                  MPU9250 (or MPU6500 w/ AK8963 on the auxiliary bus)
 */

#ifndef _INV_MPU_H_
#define _INV_MPU_H_
#include "stm32f1xx_hal.h"

//定义输出速度
#define DEFAULT_MPU_HZ  (100)		//100Hz

#define INV_X_GYRO      (0x40)
#define INV_Y_GYRO      (0x20)
#define INV_Z_GYRO      (0x10)
#define INV_XYZ_GYRO    (INV_X_GYRO | INV_Y_GYRO | INV_Z_GYRO)
#define INV_XYZ_ACCEL   (0x08)
#define INV_XYZ_COMPASS (0x01)

//移植官方MSP430 DMP驱动过来
struct int_param_s {
//#if defined EMPL_TARGET_MSP430 || defined MOTION_DRIVER_TARGET_MSP430
    void (*cb)(void);
    unsigned short pin;
    unsigned char lp_exit;
    unsigned char active_low;
//#elif defined EMPL_TARGET_UC3L0
//    unsigned long pin;
//    void (*cb)(volatile void*);
//    void *arg;
//#endif
};

#define MPU_INT_STATUS_DATA_READY       (0x0001)
#define MPU_INT_STATUS_DMP              (0x0002)
#define MPU_INT_STATUS_PLL_READY        (0x0004)
#define MPU_INT_STATUS_I2C_MST          (0x0008)
#define MPU_INT_STATUS_FIFO_OVERFLOW    (0x0010)
#define MPU_INT_STATUS_ZMOT             (0x0020)
#define MPU_INT_STATUS_MOT              (0x0040)
#define MPU_INT_STATUS_FREE_FALL        (0x0080)
#define MPU_INT_STATUS_DMP_0            (0x0100)
#define MPU_INT_STATUS_DMP_1            (0x0200)
#define MPU_INT_STATUS_DMP_2            (0x0400)
#define MPU_INT_STATUS_DMP_3            (0x0800)
#define MPU_INT_STATUS_DMP_4            (0x1000)
#define MPU_INT_STATUS_DMP_5            (0x2000)

/* Set up APIs */
/** @brief 中文说明：复位传感器、校验产品版本并配置 DMP 所需的硬件参数。 */
int mpu_init(void);
/** @brief 中文说明：初始化 MPU6050 的辅助 I2C 从机接口。 */
int mpu_init_slave(void);
/** @brief 中文说明：打开或关闭 AUX I2C 直通模式。 */
int mpu_set_bypass(unsigned char bypass_on);

/* Configuration APIs */
/** @brief 中文说明：进入低功耗加速度计模式，rate 为 0 时关闭。 */
int mpu_lp_accel_mode(unsigned char rate);
/** @brief 中文说明：配置低功耗运动中断，参数为阈值、持续时间和频率。 */
int mpu_lp_motion_interrupt(unsigned short thresh, unsigned char time,
    unsigned char lpa_freq);
/** @brief 中文说明：设置中断引脚的有效电平。 */
int mpu_set_int_level(unsigned char active_low);
/** @brief 中文说明：设置中断输出为锁存或脉冲模式。 */
int mpu_set_int_latched(unsigned char enable);

/** @brief 中文说明：打开或关闭 DMP 并恢复 FIFO 数据通路。 */
int mpu_set_dmp_state(unsigned char enable);
/** @brief 中文说明：读取 DMP 当前是否使能。 */
int mpu_get_dmp_state(unsigned char *enabled);

/** @brief 中文说明：读取当前数字低通滤波频率。 */
int mpu_get_lpf(unsigned short *lpf);
/** @brief 中文说明：按 Hz 设置 MPU6050 数字低通滤波器。 */
int mpu_set_lpf(unsigned short lpf);

/** @brief 中文说明：读取陀螺仪当前满量程范围。 */
int mpu_get_gyro_fsr(unsigned short *fsr);
/** @brief 中文说明：设置陀螺仪满量程并同步驱动内部状态。 */
int mpu_set_gyro_fsr(unsigned short fsr);

/** @brief 中文说明：读取加速度计当前满量程范围。 */
int mpu_get_accel_fsr(unsigned char *fsr);
/** @brief 中文说明：设置加速度计满量程并同步驱动内部状态。 */
int mpu_set_accel_fsr(unsigned char fsr);

/** @brief 中文说明：读取磁力计满量程；MPU6050 无磁力计时返回错误。 */
int mpu_get_compass_fsr(unsigned short *fsr);

/** @brief 中文说明：计算当前陀螺仪量程对应的一 LSB 角速度。 */
int mpu_get_gyro_sens(float *sens);
/** @brief 中文说明：计算当前加速度量程对应的一 LSB 加速度。 */
int mpu_get_accel_sens(unsigned short *sens);

/** @brief 中文说明：读取配置后的 MPU6050 采样频率。 */
int mpu_get_sample_rate(unsigned short *rate);
/** @brief 中文说明：按 Hz 设置采样频率和分频寄存器。 */
int mpu_set_sample_rate(unsigned short rate);
/** @brief 中文说明：读取磁力计采样频率。 */
int mpu_get_compass_sample_rate(unsigned short *rate);
/** @brief 中文说明：设置磁力计采样频率；MPU6050 无磁力计时为空操作。 */
int mpu_set_compass_sample_rate(unsigned short rate);

/** @brief 中文说明：读取当前写入 FIFO 的传感器组合。 */
int mpu_get_fifo_config(unsigned char *sensors);
/** @brief 中文说明：按传感器掩码配置陀螺仪和加速度计 FIFO。 */
int mpu_configure_fifo(unsigned char sensors);

/** @brief 中文说明：读取加速度计与陀螺仪是否上电。 */
int mpu_get_power_state(unsigned char *power_on);
/** @brief 中文说明：按掩码打开或关闭各轴陀螺仪、加速度计及指南针。 */
int mpu_set_sensors(unsigned char sensors);

/** @brief 中文说明：写入加速度计三轴零偏校准值。 */
int mpu_set_accel_bias(const long *accel_bias);

/* Data getter/setter APIs */
/** @brief 中文说明：读取陀螺仪三轴原始寄存器和时间戳。 */
int mpu_get_gyro_reg(short *data, unsigned long *timestamp);
/** @brief 中文说明：读取加速度计三轴原始寄存器和时间戳。 */
int mpu_get_accel_reg(short *data, unsigned long *timestamp);
/** @brief 中文说明：读取磁力计三轴数据；MPU6050 无磁力计时返回错误。 */
int mpu_get_compass_reg(short *data, unsigned long *timestamp);
/** @brief 中文说明：读取并换算芯片内部温度原始数据。 */
int mpu_get_temperature(long *data, unsigned long *timestamp);

/** @brief 中文说明：读取并清除 MPU6050 中断状态位。 */
int mpu_get_int_status(short *status);
/** @brief 中文说明：从 FIFO 读取陀螺仪、加速度及四元数数据。 */
int mpu_read_fifo(short *gyro, short *accel, unsigned long *timestamp,
    unsigned char *sensors, unsigned char *more);
/** @brief 中文说明：按指定字节数读取 FIFO 原始数据流。 */
int mpu_read_fifo_stream(unsigned short length, unsigned char *data,
    unsigned char *more);
/** @brief 中文说明：清空 FIFO 并恢复正常数据包对齐。 */
int mpu_reset_fifo(void);

/** @brief 中文说明：向 DMP 程序存储器连续写入数据。 */
int mpu_write_mem(unsigned short mem_addr, unsigned short length,
    unsigned char *data);
/** @brief 中文说明：从 DMP 程序存储器连续读取数据。 */
int mpu_read_mem(unsigned short mem_addr, unsigned short length,
    unsigned char *data);
/** @brief 中文说明：把 DMP 固件分块下载到内部存储器并启动。 */
int mpu_load_firmware(unsigned short length, const unsigned char *firmware,
    unsigned short start_addr, unsigned short sample_rate);

/** @brief 中文说明：遍历并打印 MPU6050 寄存器，供诊断使用。 */
int mpu_reg_dump(void);
/** @brief 中文说明：读取一个 MPU6050 寄存器并对空指针做保护。 */
int mpu_read_reg(unsigned char reg, unsigned char *data);
/** @brief 中文说明：执行陀螺仪和加速度计自检并返回各位结果。 */
int mpu_run_self_test(long *gyro, long *accel);
/** @brief 中文说明：注册 DMP 敲击手势回调。 */
int mpu_register_tap_cb(void (*func)(unsigned char, unsigned char));
//自行添加的一些函数
/** @brief 中文说明：预留毫秒时间戳接口；当前工程与原版均返回 0。 */
void mget_ms(unsigned long *time);
/** @brief 中文说明：把一个方向行向量编码为 InvenSense 方向标量。 */
unsigned short inv_row_2_scale(const signed char *row);
/** @brief 中文说明：把 3x3 方向矩阵编码为 DMP 方向字。 */
unsigned short inv_orientation_matrix_to_scalar(const signed char *mtx);
/** @brief 中文说明：执行自检，并把通过后的零偏写入 DMP。 */
uint8_t run_self_test(void);
/** @brief 中文说明：加载 DMP 固件、配置传感器/FIFO/方向/功能并启动 DMP。 */
uint8_t mpu_dmp_init(void);
/** @brief 中文说明：读取 DMP 四元数并换算 pitch、roll、yaw。 */
uint8_t mpu_dmp_get_data(float *pitch,float *roll,float *yaw);

#endif  /* #ifndef _INV_MPU_H_ */


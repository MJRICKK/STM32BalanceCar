/**
 * @file    mpu6050.h
 * @brief   MPU6050 寄存器访问、量程设置与原始数据读取。
 */
#ifndef MPU6050_H
#define MPU6050_H

#include "main.h"
#include "IIC.h"

/* 与 inv_mpu.c / DMP 驱动对接的底层适配宏。 */
#define delay_ms                 HAL_Delay
#define MPU_IIC_Init             IIC_GPIO_Init
#define MPU_IIC_Start            IIC_Start
#define MPU_IIC_Stop             IIC_Stop
#define MPU_IIC_Send_Byte        IIC_Send_Byte
#define MPU_IIC_Read_Byte        IIC_Read_Byte
#define MPU_IIC_Wait_Ack         IIC_Wait_Ack

#define MPU_SAMPLE_RATE_REG      0x19U
#define MPU_CFG_REG              0x1AU
#define MPU_GYRO_CFG_REG         0x1BU
#define MPU_ACCEL_CFG_REG        0x1CU
#define MPU_FIFO_EN_REG          0x23U
#define MPU_INTBP_CFG_REG        0x37U
#define MPU_INT_EN_REG           0x38U
#define MPU_ACCEL_XOUTH_REG      0x3BU
#define MPU_TEMP_OUTH_REG        0x41U
#define MPU_GYRO_XOUTH_REG       0x43U
#define MPU_USER_CTRL_REG        0x6AU
#define MPU_PWR_MGMT1_REG        0x6BU
#define MPU_PWR_MGMT2_REG        0x6CU
#define MPU_DEVICE_ID_REG        0x75U
#define MPU_ADDR                 0x68U

/** 复位并配置 MPU6050；0 表示成功。 */
uint8_t MPU_Init(void);
/** 设置陀螺仪量程：0=250、1=500、2=1000、3=2000 dps。 */
uint8_t MPU_Set_Gyro_Fsr(uint8_t fsr);
/** 设置加速度量程：0=2、1=4、2=8、3=16 g。 */
uint8_t MPU_Set_Accel_Fsr(uint8_t fsr);
/** 设置数字低通滤波器频率。 */
uint8_t MPU_Set_LPF(uint16_t lpf);
/** 设置采样频率，并自动把 LPF 设为采样率的一半。 */
uint8_t MPU_Set_Rate(uint16_t rate);
/** 读取温度，返回值单位是 0.01 摄氏度。 */
short MPU_Get_Temperature(void);
/** 读取陀螺仪三轴原始值。 */
uint8_t MPU_Get_Gyroscope(short *gx, short *gy, short *gz);
/** 读取加速度三轴原始值。 */
uint8_t MPU_Get_Accelerometer(short *ax, short *ay, short *az);
/** 连续写多个字节；0 表示成功。 */
uint8_t MPU_Write_Len(uint8_t addr, uint8_t reg, uint8_t len, uint8_t *buf);
/** 连续读多个字节；0 表示成功。 */
uint8_t MPU_Read_Len(uint8_t addr, uint8_t reg, uint8_t len, uint8_t *buf);
/** 向 MPU6050 寄存器写一个字节。 */
uint8_t MPU_Write_Byte(uint8_t reg, uint8_t data);
/** 从 MPU6050 寄存器读一个字节。 */
uint8_t MPU_Read_Byte(uint8_t reg);

#endif

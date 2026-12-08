/**
 * @file    IIC.h
 * @brief   MPU6050 专用软件 I2C（PB4=SCL，PB3=SDA）。
 */
#ifndef IIC_H
#define IIC_H

#include "main.h"

/** 初始化软件 I2C 引脚并释放总线。 */
void IIC_GPIO_Init(void);
/** 产生 I2C 起始条件。 */
void IIC_Start(void);
/** 产生 I2C 停止条件。 */
void IIC_Stop(void);
/** 发送一个字节，高位先发。 */
void IIC_Send_Byte(uint8_t data);
/** 接收一个字节；ack 为 1 时回应 ACK，为 0 时回应 NACK。 */
uint8_t IIC_Read_Byte(uint8_t ack);
/** 等待从机 ACK；0 表示应答，1 表示超时。 */
uint8_t IIC_Wait_Ack(void);
/** 发送 ACK。 */
void IIC_Ack(void);
/** 发送 NACK。 */
void IIC_NAck(void);
/** 探测地址上的设备；0 表示存在。 */
uint8_t IIC_CheckDevice(uint8_t address);

#endif

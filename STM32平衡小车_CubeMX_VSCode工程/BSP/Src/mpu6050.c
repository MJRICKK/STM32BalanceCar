/**
 * @file    mpu6050.c
 * @brief   MPU6050 基础寄存器驱动。
 */
#include "mpu6050.h"

/**
 * @brief 复位、唤醒并配置 MPU6050，最后验证 WHO_AM_I。
 */
uint8_t MPU_Init(void)
{
    uint8_t device_id;

    IIC_GPIO_Init();
    (void)MPU_Write_Byte(MPU_PWR_MGMT1_REG, 0x80U);
    HAL_Delay(100U);
    (void)MPU_Write_Byte(MPU_PWR_MGMT1_REG, 0x00U);
    (void)MPU_Set_Gyro_Fsr(3U);
    (void)MPU_Set_Accel_Fsr(0U);
    (void)MPU_Set_Rate(200U);
    (void)MPU_Write_Byte(MPU_INT_EN_REG, 0x00U);
    (void)MPU_Write_Byte(MPU_USER_CTRL_REG, 0x00U);
    (void)MPU_Write_Byte(MPU_FIFO_EN_REG, 0x00U);
    (void)MPU_Write_Byte(MPU_INTBP_CFG_REG, 0x80U);

    device_id = MPU_Read_Byte(MPU_DEVICE_ID_REG);
    if (device_id != MPU_ADDR)
    {
        return 1U;
    }

    (void)MPU_Write_Byte(MPU_PWR_MGMT1_REG, 0x01U);
    (void)MPU_Write_Byte(MPU_PWR_MGMT2_REG, 0x00U);
    (void)MPU_Set_Rate(100U);
    return 0U;
}

/**
 * @brief 将量程编号左移三位写入 GYRO_CONFIG。
 */
uint8_t MPU_Set_Gyro_Fsr(uint8_t fsr)
{
    return MPU_Write_Byte(MPU_GYRO_CFG_REG, (uint8_t)(fsr << 3U));
}

/**
 * @brief 将量程编号左移三位写入 ACCEL_CONFIG。
 */
uint8_t MPU_Set_Accel_Fsr(uint8_t fsr)
{
    return MPU_Write_Byte(MPU_ACCEL_CFG_REG, (uint8_t)(fsr << 3U));
}

/**
 * @brief 根据频率选择 MPU6050 内置数字低通滤波档位。
 */
uint8_t MPU_Set_LPF(uint16_t lpf)
{
    uint8_t configuration;

    if (lpf >= 188U) configuration = 1U;
    else if (lpf >= 98U) configuration = 2U;
    else if (lpf >= 42U) configuration = 3U;
    else if (lpf >= 20U) configuration = 4U;
    else if (lpf >= 10U) configuration = 5U;
    else configuration = 6U;

    return MPU_Write_Byte(MPU_CFG_REG, configuration);
}

/**
 * @brief 设置采样分频，范围限制为 4..1000 Hz。
 */
uint8_t MPU_Set_Rate(uint16_t rate)
{
    uint8_t divider;

    if (rate > 1000U) rate = 1000U;
    if (rate < 4U) rate = 4U;
    divider = (uint8_t)(1000U / rate - 1U);
    (void)MPU_Write_Byte(MPU_SAMPLE_RATE_REG, divider);
    return MPU_Set_LPF((uint16_t)(rate / 2U));
}

/**
 * @brief 读取内部温度寄存器并换算为 0.01 摄氏度。
 */
short MPU_Get_Temperature(void)
{
    uint8_t buffer[2];
    int16_t raw;
    float temperature;

    (void)MPU_Read_Len(MPU_ADDR, MPU_TEMP_OUTH_REG, 2U, buffer);
    raw = (int16_t)(((uint16_t)buffer[0] << 8U) | buffer[1]);
    temperature = 36.53f + (float)raw / 340.0f;
    return (short)(temperature * 100.0f);
}

/**
 * @brief 从连续六个寄存器读取 XYZ 陀螺仪原始值。
 */
uint8_t MPU_Get_Gyroscope(short *gx, short *gy, short *gz)
{
    uint8_t buffer[6];
    uint8_t result = MPU_Read_Len(MPU_ADDR, MPU_GYRO_XOUTH_REG, 6U, buffer);

    if (result == 0U)
    {
        *gx = (short)(((uint16_t)buffer[0] << 8U) | buffer[1]);
        *gy = (short)(((uint16_t)buffer[2] << 8U) | buffer[3]);
        *gz = (short)(((uint16_t)buffer[4] << 8U) | buffer[5]);
    }
    return result;
}

/**
 * @brief 从连续六个寄存器读取 XYZ 加速度原始值。
 */
uint8_t MPU_Get_Accelerometer(short *ax, short *ay, short *az)
{
    uint8_t buffer[6];
    uint8_t result = MPU_Read_Len(MPU_ADDR, MPU_ACCEL_XOUTH_REG, 6U, buffer);

    if (result == 0U)
    {
        *ax = (short)(((uint16_t)buffer[0] << 8U) | buffer[1]);
        *ay = (short)(((uint16_t)buffer[2] << 8U) | buffer[3]);
        *az = (short)(((uint16_t)buffer[4] << 8U) | buffer[5]);
    }
    return result;
}

/**
 * @brief 按“地址 + 寄存器地址 + 数据”格式连续写。
 */
uint8_t MPU_Write_Len(uint8_t addr, uint8_t reg, uint8_t len, uint8_t *buf)
{
    uint8_t index;

    IIC_Start();
    IIC_Send_Byte((uint8_t)(addr << 1U));
    if (IIC_Wait_Ack() != 0U)
    {
        IIC_Stop();
        return 1U;
    }
    IIC_Send_Byte(reg);
    (void)IIC_Wait_Ack();
    for (index = 0U; index < len; index++)
    {
        IIC_Send_Byte(buf[index]);
        if (IIC_Wait_Ack() != 0U)
        {
            IIC_Stop();
            return 1U;
        }
    }
    IIC_Stop();
    return 0U;
}

/**
 * @brief 写入寄存器地址后重新起始，并连续读取 len 字节。
 */
uint8_t MPU_Read_Len(uint8_t addr, uint8_t reg, uint8_t len, uint8_t *buf)
{
    IIC_Start();
    IIC_Send_Byte((uint8_t)(addr << 1U));
    if (IIC_Wait_Ack() != 0U)
    {
        IIC_Stop();
        return 1U;
    }
    IIC_Send_Byte(reg);
    (void)IIC_Wait_Ack();
    IIC_Start();
    IIC_Send_Byte((uint8_t)((addr << 1U) | 1U));
    (void)IIC_Wait_Ack();

    while (len > 0U)
    {
        *buf = IIC_Read_Byte((len == 1U) ? 0U : 1U);
        buf++;
        len--;
    }
    IIC_Stop();
    return 0U;
}

/**
 * @brief 向一个 MPU6050 寄存器写单字节。
 */
uint8_t MPU_Write_Byte(uint8_t reg, uint8_t data)
{
    return MPU_Write_Len(MPU_ADDR, reg, 1U, &data);
}

/**
 * @brief 从 MPU6050 单寄存器读取一个字节。
 */
uint8_t MPU_Read_Byte(uint8_t reg)
{
    uint8_t data = 0U;
    (void)MPU_Read_Len(MPU_ADDR, reg, 1U, &data);
    return data;
}

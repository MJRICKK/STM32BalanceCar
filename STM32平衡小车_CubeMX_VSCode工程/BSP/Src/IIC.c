/**
 * @file    IIC.c
 * @brief   MPU6050 软件 I2C 位操作实现。
 */
#include "IIC.h"

#define IIC_PORT       GPIOB
#define IIC_SCL_PIN    GPIO_PIN_4
#define IIC_SDA_PIN    GPIO_PIN_3

#define IIC_SCL_HIGH() HAL_GPIO_WritePin(IIC_PORT, IIC_SCL_PIN, GPIO_PIN_SET)
#define IIC_SCL_LOW()  HAL_GPIO_WritePin(IIC_PORT, IIC_SCL_PIN, GPIO_PIN_RESET)
#define IIC_SDA_HIGH() HAL_GPIO_WritePin(IIC_PORT, IIC_SDA_PIN, GPIO_PIN_SET)
#define IIC_SDA_LOW()  HAL_GPIO_WritePin(IIC_PORT, IIC_SDA_PIN, GPIO_PIN_RESET)
#define IIC_SDA_READ() HAL_GPIO_ReadPin(IIC_PORT, IIC_SDA_PIN)

/**
 * @brief 短时总线延时，大致对应原驱动的几百 kHz 软件 I2C。
 */
static void iic_delay(void)
{
    uint8_t index;
    for (index = 0U; index < 10U; index++)
    {
        __NOP();
    }
}

/**
 * @brief 配置 PB3/PB4 为开漏输出，并发出停止条件恢复空闲总线。
 */
void IIC_GPIO_Init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOB_CLK_ENABLE();
    gpio.Pin = IIC_SCL_PIN | IIC_SDA_PIN;
    gpio.Mode = GPIO_MODE_OUTPUT_OD;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(IIC_PORT, &gpio);
    IIC_Stop();
}

/**
 * @brief 在 SCL 高电平期间产生 SDA 下降沿。
 */
void IIC_Start(void)
{
    IIC_SDA_HIGH();
    IIC_SCL_HIGH();
    iic_delay();
    IIC_SDA_LOW();
    iic_delay();
    IIC_SCL_LOW();
    iic_delay();
}

/**
 * @brief 在 SCL 高电平期间产生 SDA 上升沿。
 */
void IIC_Stop(void)
{
    IIC_SDA_LOW();
    iic_delay();
    IIC_SCL_HIGH();
    iic_delay();
    IIC_SDA_HIGH();
    iic_delay();
}

/**
 * @brief 高位先发一个数据字节。
 */
void IIC_Send_Byte(uint8_t data)
{
    uint8_t bit;

    for (bit = 0U; bit < 8U; bit++)
    {
        if ((data & 0x80U) != 0U)
        {
            IIC_SDA_HIGH();
        }
        else
        {
            IIC_SDA_LOW();
        }
        iic_delay();
        IIC_SCL_HIGH();
        iic_delay();
        IIC_SCL_LOW();
        data <<= 1U;
        iic_delay();
    }
    IIC_SDA_HIGH();
}

/**
 * @brief 在 SCL 上升沿读取一位，循环八次组成一个字节。
 */
uint8_t IIC_Read_Byte(uint8_t ack)
{
    uint8_t bit;
    uint8_t value = 0U;

    IIC_SDA_HIGH();
    for (bit = 0U; bit < 8U; bit++)
    {
        value <<= 1U;
        IIC_SCL_HIGH();
        iic_delay();
        if (IIC_SDA_READ() == GPIO_PIN_SET)
        {
            value++;
        }
        IIC_SCL_LOW();
        iic_delay();
    }

    if (ack != 0U)
    {
        IIC_Ack();
    }
    else
    {
        IIC_NAck();
    }
    return value;
}

/**
 * @brief 释放 SDA 后检查从机是否在第 9 个时钟拉低总线。
 */
uint8_t IIC_Wait_Ack(void)
{
    uint8_t result;

    IIC_SDA_HIGH();
    iic_delay();
    IIC_SCL_HIGH();
    iic_delay();
    result = (IIC_SDA_READ() == GPIO_PIN_RESET) ? 0U : 1U;
    IIC_SCL_LOW();
    iic_delay();
    return result;
}

/**
 * @brief 主机拉低 SDA 产生 ACK。
 */
void IIC_Ack(void)
{
    IIC_SCL_LOW();
    IIC_SDA_LOW();
    iic_delay();
    IIC_SCL_HIGH();
    iic_delay();
    IIC_SCL_LOW();
    IIC_SDA_HIGH();
    iic_delay();
}

/**
 * @brief 主机释放 SDA 产生 NACK。
 */
void IIC_NAck(void)
{
    IIC_SCL_LOW();
    IIC_SDA_HIGH();
    iic_delay();
    IIC_SCL_HIGH();
    iic_delay();
    IIC_SCL_LOW();
    iic_delay();
}

/**
 * @brief 发送地址并检查应答，用于诊断 MPU6050 接线。
 */
uint8_t IIC_CheckDevice(uint8_t address)
{
    uint8_t result;

    IIC_GPIO_Init();
    IIC_Start();
    IIC_Send_Byte((uint8_t)(address << 1U));
    result = IIC_Wait_Ack();
    IIC_Stop();
    return result;
}

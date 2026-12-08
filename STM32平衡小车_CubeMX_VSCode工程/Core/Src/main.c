/**
 * @file    main.c
 * @brief   平衡小车主程序。
 *
 * 功能基线：资料包“标准库/370 电机”最终工程。默认编译 370 配置；
 * 在 CMake 中使用 -DCAR_VARIANT=520 可切换为原资料中的 520 参数。
 */
#include "main.h"
#include "gpio.h"
#include "i2c.h"
#include "tim.h"
#include "usart.h"
#include "balance.h"
#include "bluetooth.h"
#include "encoder.h"
#include "motor.h"
#include "oled.h"
#include "ultrasonic.h"

/** SysTick、HSE/PLL 和总线时钟配置。 */
static void SystemClock_Config(void);

/**
 * @brief 应用程序入口。
 *
 * 初始化顺序与原工程一致：系统时钟、片内外设、OLED、MPU6050/DMP、
 * 编码器、电机 PWM、蓝牙接收；最后进入测距与显示循环。
 */
int main(void)
{
    int distance_cm;

    HAL_Init();
    SystemClock_Config();

    MX_GPIO_Init();
    /* 与原工程一致：DMP 初始化完成前不响应 IMU 数据就绪中断。 */
    HAL_NVIC_DisableIRQ(EXTI9_5_IRQn);
    MX_I2C1_Init();
    MX_TIM3_Init();
    MX_TIM1_Init();
    MX_TIM2_Init();
    MX_TIM4_Init();
    MX_USART3_UART_Init();

    OLED_Init();
    OLED_Clear();

    MPU_Init();
    mpu_dmp_init();
    BALANCE_Init();
    BLUETOOTH_Init();

    OLED_ShowString(0, 3, (uint8_t *)"jiao du:", 12);
    OLED_ShowString(0, 4, (uint8_t *)"ju li:", 12);
    OLED_ShowString(0, 5, (uint8_t *)"sd:", 12);

    while (1)
    {
        distance_cm = ULTRASONIC_MeasureBlockingAverage(3);
        OLED_Float(3, 70, BALANCE_GetPitch(), 1);
        OLED_Float(4, 64, (float)distance_cm, 1);

#if CAR_VARIANT == 520
        OLED_Num3(8, 5,
                  (int)((BALANCE_GetEncoderLeft() +
                         BALANCE_GetEncoderRight()) * 2.38f));
#else
        OLED_Num3(8, 5, BALANCE_GetEncoderLeft());
        OLED_Num3(8, 6, BALANCE_GetEncoderRight());
#endif
    }
}

/**
 * @brief 将 STM32F103 配置为 HSE 8 MHz 经 PLL x9 得到 72 MHz。
 */
static void SystemClock_Config(void)
{
    RCC_OscInitTypeDef osc = {0};
    RCC_ClkInitTypeDef clk = {0};

    osc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    osc.HSEState = RCC_HSE_ON;
    osc.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
    osc.HSIState = RCC_HSI_ON;
    osc.PLL.PLLState = RCC_PLL_ON;
    osc.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    osc.PLL.PLLMUL = RCC_PLL_MUL9;
    if (HAL_RCC_OscConfig(&osc) != HAL_OK)
    {
        Error_Handler();
    }

    clk.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                    RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    clk.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    clk.AHBCLKDivider = RCC_SYSCLK_DIV1;
    clk.APB1CLKDivider = RCC_HCLK_DIV2;
    clk.APB2CLKDivider = RCC_HCLK_DIV1;
    if (HAL_RCC_ClockConfig(&clk, FLASH_LATENCY_2) != HAL_OK)
    {
        Error_Handler();
    }
}

/**
 * @brief 初始化失败时关闭中断并停留，便于调试器定位故障。
 */
void Error_Handler(void)
{
    __disable_irq();
    while (1)
    {
        __NOP();
    }
}

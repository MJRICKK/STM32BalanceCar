/**
 * @file    ultrasonic.c
 * @brief   HC-SR04 测距，保持原工程“三次采样、每次间隔 100 ms”的动作。
 */
#include "ultrasonic.h"
#include "balance.h"
#include "tim.h"

/**
 * @brief 启用 DWT 周期计数器，用于高精度 1 us 级等待。
 */
void ULTRASONIC_Init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0U;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    HAL_TIM_Base_Stop(&htim3);
}

/**
 * @brief 忙等指定的微秒数。
 * @param us 需要等待的微秒数。
 */
static void ultrasonic_delay_us(uint32_t us)
{
    uint32_t cycles = us * (SystemCoreClock / 1000000U);
    uint32_t start = DWT->CYCCNT;

    while ((DWT->CYCCNT - start) < cycles)
    {
        __NOP();
    }
}

/**
 * @brief 完成一次 HC-SR04 测量。
 * @return 距离（cm）；超时后最多保留当前可测结果。
 */
static int ultrasonic_measure_once(void)
{
    uint32_t timeout;
    uint32_t pulse_us;

    HAL_GPIO_WritePin(GPIOA, ULTRASONIC_TRIG_PIN, GPIO_PIN_SET);
    ultrasonic_delay_us(20U);
    HAL_GPIO_WritePin(GPIOA, ULTRASONIC_TRIG_PIN, GPIO_PIN_RESET);

    /* 原工程持续等待 ECHO 上升；无限等待时按车型超时，并重新触发。 */
    timeout = BALANCE_ULTRASONIC_TIMEOUT_US;
    while (HAL_GPIO_ReadPin(GPIOA, ULTRASONIC_ECHO_PIN) == GPIO_PIN_RESET)
    {
        ultrasonic_delay_us(BALANCE_ULTRASONIC_RETRY_US);
        if (timeout <= BALANCE_ULTRASONIC_RETRY_US)
        {
            HAL_GPIO_WritePin(GPIOA, ULTRASONIC_TRIG_PIN, GPIO_PIN_SET);
            ultrasonic_delay_us(20U);
            HAL_GPIO_WritePin(GPIOA, ULTRASONIC_TRIG_PIN, GPIO_PIN_RESET);
            timeout = BALANCE_ULTRASONIC_TIMEOUT_US;
        }
        else
        {
            timeout -= BALANCE_ULTRASONIC_RETRY_US;
        }
    }

    __HAL_TIM_SET_COUNTER(&htim3, 0U);
    HAL_TIM_Base_Start(&htim3);
    while (HAL_GPIO_ReadPin(GPIOA, ULTRASONIC_ECHO_PIN) == GPIO_PIN_SET)
    {
        __NOP();
    }
    HAL_TIM_Base_Stop(&htim3);

    pulse_us = __HAL_TIM_GET_COUNTER(&htim3);
    {
        int distance_cm = (int)((float)pulse_us / 58.0f);
#if CAR_VARIANT == 520
        if (distance_cm > BALANCE_ULTRASONIC_MAX_CM)
        {
            distance_cm = BALANCE_ULTRASONIC_MAX_CM;
        }
#endif
        return distance_cm;
    }
}

/**
 * @brief 测量多次（原版为 3 次）并取算术平均值。
 *
 * 每次测量后延时 100 ms，这是原工程测距循环节拍的一部分。
 */
int ULTRASONIC_MeasureBlockingAverage(uint8_t samples)
{
    uint32_t sum = 0U;
    uint8_t index;

    if (samples == 0U)
    {
        return 0;
    }

    for (index = 0U; index < samples; index++)
    {
        sum += (uint32_t)ultrasonic_measure_once();
        HAL_Delay(100U);
    }

    g_ultrasonic_distance_cm = (int)(sum / samples);
    return g_ultrasonic_distance_cm;
}

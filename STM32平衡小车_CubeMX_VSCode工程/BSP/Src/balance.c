/**
 * @file    balance.c
 * @brief   平衡小车闭环控制。
 *
 * 控制周期由 MPU6050 的 DMP 数据就绪信号触发，原工程 DMP 输出频率为
 * 100 Hz，因此周期为 10 ms。该路径保持原工程的中断内计算和电机输出。
 */
#include "balance.h"
#include "encoder.h"
#include "motor.h"
#include "tim.h"
#include "ultrasonic.h"

volatile float g_pitch;
volatile float g_roll;
volatile float g_yaw;
volatile int g_encoder_left;
volatile int g_encoder_right;
volatile int g_ultrasonic_distance_cm;

volatile uint8_t g_fore;
volatile uint8_t g_back;
volatile uint8_t g_left;
volatile uint8_t g_right;

static short gyro_x;
static short gyro_y;
static short gyro_z;
static short accel_x;
static short accel_y;
static short accel_z;
static uint8_t integrator_reset_request;

static float target_speed;
static float target_turn;
static float turn_damping = 0.6f;

static int vertical_output;
static int velocity_output;
static int turn_output;

/**
 * @brief 启动控制外设并清空初始给定值和电机输出。
 */
void BALANCE_Init(void)
{
    ULTRASONIC_Init();

    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_4);
    HAL_TIM_Encoder_Start(&htim2, TIM_CHANNEL_ALL);
    HAL_TIM_Encoder_Start(&htim4, TIM_CHANNEL_ALL);
    HAL_TIM_Base_Stop(&htim3);

    Motor_Load(0, 0);
    target_speed = 0.0f;
    target_turn = 0.0f;
    turn_damping = 0.6f;
    integrator_reset_request = 0U;

    __HAL_GPIO_EXTI_CLEAR_IT(IMU_INT_PIN);
    HAL_NVIC_EnableIRQ(EXTI9_5_IRQn);
}

/**
 * @brief 原 EXTI9_5_IRQHandler 中控制主体的 HAL 结构化实现。
 *
 * 采样、蓝牙速度爬坡、三环计算、PWM 限幅和安全倾倒保护均在同一
 * 10 ms 周期内完成，执行顺序与原工程一致。
 */
void BALANCE_ControlCycle(void)
{
    int pwm_output;

    g_encoder_left = -Read_Speed(&htim2);
    g_encoder_right = Read_Speed(&htim4);

    /* 原工程对 DMP 的 pitch/roll 输出按安装方向做了变量交换。 */
    (void)mpu_dmp_get_data((float *)&g_roll, (float *)&g_pitch, (float *)&g_yaw);
    (void)MPU_Get_Gyroscope(&gyro_y, &gyro_x, &gyro_z);
    (void)MPU_Get_Accelerometer(&accel_x, &accel_y, &accel_z);

    if ((g_fore == 0U) && (g_back == 0U))
    {
        target_speed = 0.0f;
    }

#if CAR_VARIANT == 520
    if (g_fore == 1U)
    {
        if (g_ultrasonic_distance_cm < 50)
        {
            target_speed += 1.0f;
        }
        else
        {
            target_speed -= 1.0f;
        }
    }
    if (g_back == 1U)
    {
        target_speed += 1.0f;
    }
#else
    if (g_fore == 1U)
    {
        target_speed -= 1.0f;
    }
    if ((g_back == 1U) && (g_ultrasonic_distance_cm >= 50))
    {
        target_speed += 1.0f;
    }
#endif

    if (target_speed > BALANCE_SPEED_LIMIT)
    {
        target_speed = BALANCE_SPEED_LIMIT;
    }
    else if (target_speed < -BALANCE_SPEED_LIMIT)
    {
        target_speed = -BALANCE_SPEED_LIMIT;
    }

    if ((g_left == 0U) && (g_right == 0U))
    {
        target_turn = 0.0f;
    }
    if (g_left == 1U)
    {
        target_turn += 30.0f;
    }
    if (g_right == 1U)
    {
        target_turn -= 30.0f;
    }

    if (target_turn > BALANCE_TURN_LIMIT)
    {
        target_turn = BALANCE_TURN_LIMIT;
    }
    else if (target_turn < -BALANCE_TURN_LIMIT)
    {
        target_turn = -BALANCE_TURN_LIMIT;
    }

    /* 无转向命令时启用偏航阻尼；收到左右命令时关闭阻尼。 */
    if ((g_left == 0U) && (g_right == 0U))
    {
        turn_damping = 0.6f * BALANCE_TURN_DAMP_SIGN;
    }
    else
    {
        turn_damping = 0.0f;
    }

    velocity_output = Velocity((int)target_speed,
                               g_encoder_left,
                               g_encoder_right);
    vertical_output = Vertical((float)velocity_output, g_pitch, (float)gyro_y);
    turn_output = Turn((float)gyro_z, target_turn);

    pwm_output = vertical_output;
    g_motor_left = pwm_output - turn_output;
    g_motor_right = pwm_output + turn_output;

    Motor_Limit(&g_motor_left, &g_motor_right);
    Motor_Load(g_motor_left, g_motor_right);
    Motor_SafetyStop(0.0f, g_pitch);
}

/**
 * @brief 直立环 PD：Kp * 角度误差 + Kd * 角速度。
 * @param target_angle 原工程的期望角度（速度环输出叠加机械中值）。
 * @param measured_angle DMP 得到的俯仰角。
 * @param gyro_y 与俯仰方向对应的陀螺仪轴。
 * @return 未限幅的直立环 PWM 输出。
 */
int Vertical(float target_angle, float measured_angle, float gyro_y)
{
    return (int)(BALANCE_VERTICAL_KP * (measured_angle - target_angle) +
                 BALANCE_VERTICAL_KD * gyro_y);
}

/**
 * @brief 速度环 PI：先低通滤波，再积分并限幅，最后输出 PWM 修正。
 * @param target_speed 目标速度。
 * @param encoder_left 左轮增量。
 * @param encoder_right 右轮增量。
 * @return 速度环输出，供直立环修正目标角度。
 */
int Velocity(int target_speed, int encoder_left, int encoder_right)
{
    static int integral;
    static int filtered_last;
    float error;
    float filtered;
    int output;

    error = (float)(encoder_left + encoder_right) - (float)target_speed;
    filtered = 0.3f * error + 0.7f * (float)filtered_last;
    filtered_last = (int)filtered;
    integral += (int)filtered;

    if (integral > BALANCE_INTEGRAL_LIMIT)
    {
        integral = BALANCE_INTEGRAL_LIMIT;
    }
    else if (integral < -BALANCE_INTEGRAL_LIMIT)
    {
        integral = -BALANCE_INTEGRAL_LIMIT;
    }

    if (integrator_reset_request != 0U)
    {
        integral = 0;
        integrator_reset_request = 0U;
    }

    output = (int)(BALANCE_VELOCITY_KP * filtered +
                   BALANCE_VELOCITY_KI * (float)integral);
    return output;
}

/**
 * @brief 转向环：陀螺仪 Z 轴阻尼项与蓝牙目标转向项叠加。
 * @param gyro_z 偏航角速度原始值。
 * @param target_turn 蓝牙转向积分目标。
 * @return 左右轮的差速修正量。
 */
int Turn(float gyro_z, float target_turn)
{
    return (int)(turn_damping * gyro_z + 20.0f * target_turn);
}

/**
 * @brief 供 Motor_SafetyStop 通知速度环清空积分。
 */
void BALANCE_RequestIntegratorReset(void)
{
    integrator_reset_request = 1U;
}

/**
 * @brief 读取 OLED 使用的俯仰角。
 */
float BALANCE_GetPitch(void)
{
    return g_pitch;
}

/**
 * @brief 读取左轮最近一次 10 ms 编码器增量。
 */
int BALANCE_GetEncoderLeft(void)
{
    return g_encoder_left;
}

/**
 * @brief 读取右轮最近一次 10 ms 编码器增量。
 */
int BALANCE_GetEncoderRight(void)
{
    return g_encoder_right;
}

/**
 * @brief HAL 外部中断回调：PB5 下降沿时立即执行一个控制周期。
 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if ((GPIO_Pin == IMU_INT_PIN) &&
        (HAL_GPIO_ReadPin(GPIOB, IMU_INT_PIN) == GPIO_PIN_RESET))
    {
        BALANCE_ControlCycle();
    }
}

# STM32 平衡小车 CubeMX + VS Code 工程说明

## 1. 工程目标与基线

本工程把资料包中的 STM32F103C8T6 平衡小车代码整理为 STM32CubeMX 外设层、HAL BSP 驱动层和 VS Code/CMake 构建工程。

功能基线采用资料包的“标准库/370 电机”最终工程。资料包还提供“520 电机”工程，其引脚相同，但电机与姿态方向、PID 极性、PWM 限幅、速度上限、测距超时和显示计算不同。本工程通过 `CAR_VARIANT` 同时保留两套参数：

- 默认：`CAR_VARIANT=370`
- 切换：`cmake --preset debug-520`

不能直接照搬资料包中旧 HAL 示例当作最终控制代码。旧 HAL 示例存在以下功能差异：

| 项目 | 旧 HAL 示例 | 最终标准库/本工程 |
| --- | --- | --- |
| 蓝牙 0x05 | 后退 | 前进 |
| 蓝牙 0x01 | 前进 | 后退 |
| 测距 | 主循环单次触发 | 3 次测量取平均，每次间隔 100 ms |
| 控制触发 | PB5 EXTI，但 PID 参数不同 | PB5 下降沿，DMP 100 Hz |
| 电机映射 | 左右 PWM/方向组合不同 | 左 PB14/PB15+PA8，右 PB13/PB12+PA11 |
| DMP 姿态映射 | 直接使用 roll | 保持原工程的 pitch/roll 变量交换 |

## 2. 硬件与软件环境

### 2.1 MCU

- 型号：STM32F103C8T6
- 内核：Cortex-M3
- Flash：64 KB
- SRAM：20 KB
- 外部晶振：8 MHz
- 系统频率：72 MHz

### 2.2 软件

- STM32CubeMX 6.10 或更高版本
- STM32Cube FW_F1 V1.8.7
- VS Code
- CMake 3.22 或更高
- Ninja
- ARM GNU Toolchain，推荐随 STM32CubeCLT 安装的 `arm-none-eabi-gcc`
- 扩展：CMake Tools、C/C++、Cortex-Debug

## 3. CubeMX 配置步骤

### 3.1 新建工程

1. 打开 STM32CubeMX，选择 `File -> New Project`。
2. 搜索 `STM32F103C8Tx`，选择 LQFP48 封装。
3. 也可以直接打开本工程的 `STM32BalanceCar.ioc`，所有配置均已存在。

### 3.2 RCC 与 SYS

1. `System Core -> RCC`。
2. 高速时钟选择 `Crystal/Ceramic Resonator`。
3. `System Core -> SYS`，Debug 选择 `Serial Wire`。
4. `Clock Configuration` 中设置 HSE=8 MHz、PLL x9、SYSCLK=72 MHz。
5. AHB=72 MHz，APB1=36 MHz，APB2=72 MHz，Flash Latency=2。

PB3 和 PB4 原为 JTAG 引脚。工程通过 `__HAL_AFIO_REMAP_SWJ_NOJTAG()` 仅关闭 JTAG、保留 SWD，从而释放 PB3/PB4 给 MPU6050 软件 I2C。

### 3.3 GPIO 引脚

| 引脚 | 模式 | 功能 |
| --- | --- | --- |
| PA2 | Input, No Pull | HC-SR04 ECHO |
| PA3 | Output Push-Pull | HC-SR04 TRIG |
| PB3 | Output Open-Drain | MPU6050 软件 I2C SDA |
| PB4 | Output Open-Drain | MPU6050 软件 I2C SCL |
| PB5 | EXTI Falling, Pull-Up | MPU6050 DMP 数据就绪 |
| PB12 | Output Push-Pull | 右电机方向 B |
| PB13 | Output Push-Pull | 右电机方向 A |
| PB14 | Output Push-Pull | 左电机方向 A |
| PB15 | Output Push-Pull | 左电机方向 B |

PB3/PB4 默认输出高电平，使开漏总线处于释放状态。

### 3.4 I2C1

1. `Connectivity -> I2C1` 选择 I2C。
2. 引脚配置为 `PB8=I2C1_SCL`、`PB9=I2C1_SDA`。
3. 在 GPIO 设置中启用 I2C1 Remap。
4. 参数：Standard Mode，100 kHz，7 位地址，无通用调用，无时钟延展。

OLED 从地址为 `0x78`。命令控制字节为 `0x00`，数据控制字节为 `0x40`。

### 3.5 TIM1 电机 PWM

- Clock Source：Internal Clock
- Prescaler：0
- Counter Period：7199
- Counter Mode：Up
- PWM CH1：PA8
- PWM CH4：PA11
- PWM Mode：PWM1
- Pulse 初值：0

TIM1 计数时钟为 72 MHz，PWM 频率为 `72 MHz / (7199 + 1) = 10 kHz`。比较值范围 0..7200。

### 3.6 TIM2 与 TIM4 编码器

| 参数 | TIM2 左轮 | TIM4 右轮 |
| --- | --- | --- |
| 引脚 | PA0/PA1 | PB6/PB7 |
| Encoder Mode | TI1 and TI2 | TI1 and TI2 |
| Prescaler | 0 | 0 |
| Period | 65535 | 65535 |
| Input Filter | 10 | 10 |
| Polarity | Rising | Rising |

TI12 模式根据 A/B 相序加减计数。每 10 ms 读取一次有符号 16 位增量并清零。左轮读取值取反，以补偿两轮相对安装 180 度造成的方向差异。

### 3.7 TIM3 超声波计时

- Clock Source：Internal Clock
- Prescaler：71
- Counter Period：65535
- Counter Mode：Up
- 不开启更新中断

定时器输入时钟为 72 MHz，分频后为 1 MHz，即计数单位 1 us。ECHO 高电平期间计数值除以 58 得到厘米距离。

### 3.8 USART3 蓝牙

- TX：PB10
- RX：PB11
- Baud Rate：9600
- Word Length：8 bits
- Stop Bits：1
- Parity：None
- Flow Control：None
- USART3 global interrupt：使能

USART3 中断优先级为抢占 2、子优先级 2。每完成一字节接收，HAL 回调解析命令并重新挂接 `HAL_UART_Receive_IT()`。

### 3.9 NVIC

- EXTI9_5：抢占 0，子优先级 0
- USART3：抢占 2，子优先级 2
- SysTick：优先级 15

MPU6050 姿态控制优先级高于蓝牙接收，保证 10 ms 控制周期尽量不被串口处理打断。

### 3.10 Project Manager

- Project Name：`STM32BalanceCar`
- Application Structure：Advanced
- Toolchain：CMake
- Firmware Package：`STM32Cube FW_F1 V1.8.7`
- Heap：0x200
- Stack：0x400

修改 `.ioc` 并重新生成后，应检查 CubeMX 是否覆盖 `Core/Src/main.c`、`gpio.c`、`tim.c` 等文件。自行编写的控制代码位于 `BSP/`，不会被 CubeMX 删除。

## 4. 目录和文件职责

### 4.1 工程根目录

| 文件 | 作用 |
| --- | --- |
| `STM32BalanceCar.ioc` | CubeMX 工程配置 |
| `CMakeLists.txt` | 源文件列表、宏、Include、链接参数和固件后处理 |
| `CMakePresets.json` | 370/520 两套 CMake 预设 |
| `startup_stm32f103xb.s` | 中断向量表和启动代码 |
| `STM32F103C8Tx_FLASH.ld` | 64 KB Flash、20 KB RAM 链接脚本 |

### 4.2 Core 外设层

| 文件 | 实现内容 |
| --- | --- |
| `Core/Inc/main.h` | MCU HAL 头文件、IMU/超声波引脚宏、错误处理接口 |
| `Core/Src/main.c` | 主初始化、72 MHz 时钟、OLED/MPU/DMP 启动和显示循环 |
| `Core/Inc/gpio.h`、`Core/Src/gpio.c` | 电机方向、超声波、IMU 中断和软件 I2C 引脚初始化 |
| `Core/Inc/i2c.h`、`Core/Src/i2c.c` | OLED 硬件 I2C1 初始化及 PB8/PB9 重映射 |
| `Core/Inc/tim.h`、`Core/Src/tim.c` | TIM1 PWM、TIM2/TIM4 编码器、TIM3 1 MHz 计时 |
| `Core/Inc/usart.h`、`Core/Src/usart.c` | USART3 9600 bps 初始化和中断优先级 |
| `Core/Inc/stm32f1xx_it.h`、`Core/Src/stm32f1xx_it.c` | SysTick、EXTI9_5、USART3 与异常入口 |
| `Core/Src/stm32f1xx_hal_msp.c` | HAL 全局时钟、SWD 保留和 JTAG 关闭 |
| `Core/Inc/stm32f1xx_hal_conf.h` | HAL 模块开关和 HSE=8 MHz 等常量 |
| `Core/Src/system_stm32f1xx.c` | CMSIS 系统启动和 SystemCoreClock 更新 |

### 4.3 BSP 应用层

| 文件 | 实现内容 |
| --- | --- |
| `BSP/Inc/balance_config.h` | 370/520 的 PID、限幅、速度、超时和极性参数 |
| `BSP/Inc/balance.h`、`BSP/Src/balance.c` | 姿态状态、10 ms 控制周期、三环算法、EXTI 回调 |
| `BSP/Inc/motor.h`、`BSP/Src/motor.c` | 左右方向脚、PWM 装填、限幅和倾倒停机 |
| `BSP/Inc/encoder.h`、`BSP/Src/encoder.c` | 读取有符号编码器增量并清零计数器 |
| `BSP/Inc/ultrasonic.h`、`BSP/Src/ultrasonic.c` | HC-SR04 脉冲、1 MHz 计时、3 次平均和 100 ms 间隔 |
| `BSP/Inc/bluetooth.h`、`BSP/Src/bluetooth.c` | 单字节蓝牙接收、命令映射和发送 |
| `BSP/Inc/oled.h`、`BSP/Src/oled.c` | SSD1306 初始化、清屏、字符、数字、浮点和汉字显示 |
| `BSP/Inc/oledfont.h` | 6x8、8x16 ASCII 字模及 16x16 汉字字模 |
| `BSP/Inc/IIC.h`、`BSP/Src/IIC.c` | MPU6050 专用软件 I2C 起始、停止、读写和 ACK |
| `BSP/Inc/mpu6050.h`、`BSP/Src/mpu6050.c` | MPU6050 寄存器读写、量程、采样率和原始数据 |

### 4.4 InvenSense DMP 层

| 文件 | 实现内容 |
| --- | --- |
| `ThirdParty/InvenSense/inv_mpu.c` | MPU6050 初始化、FIFO、量程、低通、中断和自检 |
| `ThirdParty/InvenSense/inv_mpu.h` | InvenSense 公共 API 与传感器位定义 |
| `ThirdParty/InvenSense/inv_mpu_dmp_motion_driver.c` | DMP 固件、方向、FIFO 频率、功能和事件 API |
| `ThirdParty/InvenSense/inv_mpu_dmp_motion_driver.h` | DMP 特性位及公共声明 |
| `ThirdParty/InvenSense/dmpKey.h` | DMP 固件变量地址键值 |
| `ThirdParty/InvenSense/dmpmap.h` | DMP 内部变量内存映射 |

第三方驱动函数和声明均保留了官方参数说明，并增加了逐函数中文摘要。工程自己的业务 API 使用 Doxygen 风格中文注释。

## 5. 文件之间如何串联

### 5.1 启动调用链

```text
上电复位
  -> Reset_Handler
  -> SystemInit
  -> main
     -> HAL_Init
     -> SystemClock_Config        HSE 8 MHz -> PLL x9 -> 72 MHz
     -> MX_GPIO_Init
     -> 关闭 EXTI9_5            防止 DMP 尚未初始化时进入控制回调
     -> MX_I2C1_Init
     -> MX_TIM3_Init
     -> MX_TIM1_Init
     -> MX_TIM2_Init
     -> MX_TIM4_Init
     -> MX_USART3_UART_Init
     -> OLED_Init / OLED_Clear
     -> MPU_Init
     -> mpu_dmp_init
     -> BALANCE_Init
        -> 启动 PWM、TIM2/TIM4 编码器
        -> 开启 EXTI9_5
     -> BLUETOOTH_Init
     -> 主循环
```

### 5.2 10 ms 姿态控制链

```text
MPU6050 DMP 数据就绪
  -> PB5 下降沿
  -> EXTI9_5_IRQHandler
  -> HAL_GPIO_EXTI_IRQHandler
  -> HAL_GPIO_EXTI_Callback
  -> BALANCE_ControlCycle
     -> Read_Speed(TIM2) / Read_Speed(TIM4)
     -> mpu_dmp_get_data
     -> MPU_Get_Gyroscope / MPU_Get_Accelerometer
     -> 解析蓝牙前后左右状态
     -> Velocity
     -> Vertical
     -> Turn
     -> Motor_Limit
     -> Motor_Load
     -> Motor_SafetyStop
```

### 5.3 主循环测距与显示链

```text
main while
  -> ULTRASONIC_MeasureBlockingAverage(3)
     -> PA3 TRIG 高电平 20 us
     -> 等待 PA2 ECHO 上升
     -> TIM3 以 1 us 计数
     -> 等待 ECHO 下降
     -> 距离 = 计数 / 58
     -> 累计 3 次并除以 3
     -> 每次测量后 HAL_Delay(100)
  -> OLED_Float / OLED_Num3
     -> SSD1306 通过 PB8/PB9 硬件 I2C1 显示
```

### 5.4 蓝牙命令链

```text
USART3 接收完成
  -> USART3_IRQHandler
  -> HAL_UART_IRQHandler
  -> HAL_UART_RxCpltCallback
  -> bluetooth_apply_command
  -> g_fore/g_back/g_left/g_right
  -> 下个 10 ms 控制周期读取
```

## 6. 控制算法

### 6.1 直立环 PD

```text
vertical_out = Vertical_Kp * (pitch - target_angle)
             + Vertical_Kd * gyro_y
```

机械中值在原 370/520 工程中均为 0。速度环输出叠加到目标角度，使小车在平衡的同时产生缓慢速度修正。

### 6.2 速度环 PI

```text
error = encoder_left + encoder_right - target_speed
filtered = 0.3 * error + 0.7 * filtered_last
integral = clamp(integral + filtered, -limit, +limit)
velocity_out = Velocity_Kp * filtered + Velocity_Ki * integral
```

370 的积分限幅为 ±10000，520 为 ±20000。倾倒保护后立即清除积分，防止再次扶正时出现大幅冲击。

### 6.3 转向环

```text
turn_out = turn_damping * gyro_z + 20 * target_turn
```

无左右命令时启用陀螺仪阻尼；收到左右命令时关闭阻尼。左右命令每 10 ms 增加 30，最终目标限制在 370 的 ±80 或 520 的 ±100。

### 6.4 电机差速

```text
motor_left  = vertical_out - turn_out
motor_right = vertical_out + turn_out
```

两个输出分别限幅后写入 H 桥方向和 TIM1 比较寄存器。

## 7. 370 与 520 参数对照

| 参数 | 370 | 520 |
| --- | --- | --- |
| PWM 上限 | 5000 | 7200 |
| Vertical_Kp | 250 | -400 |
| Vertical_Kd | 0.6 | -1.92 |
| Velocity_Kp | 0.65 | -0.44 |
| Velocity_Ki | 0.00325 | -0.0022 |
| 前后目标上限 | 15 | 40 |
| 左右目标上限 | 80 | 100 |
| 速度积分限幅 | 10000 | 20000 |
| 无转向时阻尼符号 | -0.6 | +0.6 |
| 前进命令速度变化 | -1/周期 | 距离小于 50 cm 时 +1，否则 -1 |
| 后退命令速度变化 | 距离不小于 50 cm 时 +1 | +1 |
| ECHO 等待超时 | 约 30 ms | 约 40 ms |
| 显示速度 | 左右编码器分别显示 | 左右和乘 2.38 后显示 |

## 8. 主要 API

### 8.1 应用与电机

| API | 参数 | 返回值 | 功能 |
| --- | --- | --- | --- |
| `BALANCE_Init()` | 无 | 无 | 启动定时器、清电机输出、开启 IMU 外部中断 |
| `BALANCE_ControlCycle()` | 无 | 无 | 执行一周期采样、三环计算和电机输出 |
| `Vertical(target_angle, measured_angle, gyro_y)` | 目标角、实测角、Y 轴角速度 | PWM 修正 | 直立 PD |
| `Velocity(target_speed, encoder_left, encoder_right)` | 目标速度、左右编码器 | PWM 修正 | 速度 PI |
| `Turn(gyro_z, target_turn)` | Z 轴角速度、目标转向 | 差速修正 | 转向阻尼与目标叠加 |
| `Read_Speed(htim)` | TIM2 或 TIM4 句柄 | 有符号增量 | 读计数并清零 |
| `Motor_Load(left, right)` | 左右有符号 PWM | 无 | 设置方向脚和比较寄存器 |
| `Motor_Limit(&left, &right)` | 输出变量地址 | 无 | 对称限幅 |
| `Motor_SafetyStop(target_angle, measured_angle)` | 目标角、实测角 | 无 | 偏差大于 60 度时停机 |

### 8.2 传感器与显示

| API | 参数 | 返回值 | 功能 |
| --- | --- | --- | --- |
| `ULTRASONIC_Init()` | 无 | 无 | 启用 DWT 微秒计数，停止 TIM3 |
| `ULTRASONIC_MeasureBlockingAverage(samples)` | 采样次数 | 厘米 | 执行多次测距并平均 |
| `OLED_Init()` | 无 | 无 | 等待 800 ms，写入 SSD1306 初始化命令 |
| `OLED_Clear()` | 无 | 无 | 8 页全部写零 |
| `OLED_ShowString(x, page, text, size)` | 列、页、字符串、字号 | 无 | 显示 ASCII 字符串 |
| `OLED_ShowNumber(x, page, number, length, size)` | 位置、数值、长度、字号 | 无 | 显示定长无符号整数 |
| `OLED_Float(page, x, value, decimals)` | 页、列、数值、小数位 | 无 | 显示有符号浮点值 |
| `OLED_Num3(x, page, number)` | 列、页、整数 | 无 | 显示符号和三位数字 |
| `BLUETOOTH_Init()` | 无 | 无 | 启动一字节 UART 中断接收 |
| `BLUETOOTH_SendString(text)` | 字符串 | 无 | USART3 发送 |

### 8.3 MPU6050 寄存器 API

| API | 参数 | 返回值 | 功能 |
| --- | --- | --- | --- |
| `MPU_Init()` | 无 | 0 成功 | 复位、唤醒、量程、采样率和 ID 校验 |
| `MPU_Set_Gyro_Fsr(fsr)` | 0..3 | 0 成功 | 设置陀螺仪 ±250..±2000 dps |
| `MPU_Set_Accel_Fsr(fsr)` | 0..3 | 0 成功 | 设置加速度 ±2..±16 g |
| `MPU_Set_LPF(hz)` | 频率 | 0 成功 | 设置数字低通滤波 |
| `MPU_Set_Rate(hz)` | 4..1000 | 0 成功 | 设置采样率和自动 LPF |
| `MPU_Get_Temperature()` | 无 | 0.01 C | 读取温度 |
| `MPU_Get_Gyroscope(&gx, &gy, &gz)` | 三轴指针 | 0 成功 | 读陀螺仪原始值 |
| `MPU_Get_Accelerometer(&ax, &ay, &az)` | 三轴指针 | 0 成功 | 读加速度原始值 |
| `MPU_Write_Len()` | 地址、寄存器、长度、缓冲 | 0 成功 | 连续写 |
| `MPU_Read_Len()` | 地址、寄存器、长度、缓冲 | 0 成功 | 连续读 |
| `MPU_Write_Byte()` | 寄存器、数据 | 0 成功 | 单字节写 |
| `MPU_Read_Byte()` | 寄存器 | 数据 | 单字节读 |

### 8.4 软件 I2C API

| API | 功能 |
| --- | --- |
| `IIC_GPIO_Init()` | 配置 PB3/PB4 开漏输出并释放总线 |
| `IIC_Start()` | SCL 高时 SDA 由高到低 |
| `IIC_Stop()` | SCL 高时 SDA 由低到高 |
| `IIC_Send_Byte(data)` | 高位先发一字节 |
| `IIC_Read_Byte(ack)` | 读一字节并发送 ACK/NACK |
| `IIC_Wait_Ack()` | 检测第 9 个时钟的 ACK |
| `IIC_Ack()` / `IIC_NAck()` | 主动发送 ACK/NACK |
| `IIC_CheckDevice(address)` | 探测 7 位地址设备 |

### 8.5 DMP API

常用入口：

| API | 功能 |
| --- | --- |
| `mpu_init()` | 初始化 MPU6050 官方驱动 |
| `mpu_dmp_init()` | 加载 DMP 固件并打开 6 轴四元数 |
| `mpu_dmp_get_data(&pitch, &roll, &yaw)` | 读取 DMP 并换算欧拉角 |
| `dmp_load_motion_driver_firmware()` | 下载 DMP 固件 |
| `dmp_set_orientation()` | 设置安装方向 |
| `dmp_enable_feature()` | 启用四元数、手势、陀螺仪校准 |
| `dmp_set_fifo_rate()` | 设置 DMP 输出 100 Hz |
| `mpu_set_sensors()` | 打开 XYZ 陀螺仪和加速度计 |
| `mpu_configure_fifo()` | 配置传感器 FIFO |
| `mpu_set_dmp_state()` | 打开 DMP |

其余量程、滤波器、FIFO、自检、手势和计步 API 在 `inv_mpu.h`、`inv_mpu_dmp_motion_driver.h` 及对应 `.c` 文件中均有逐函数中文摘要。

## 9. 启动时间与动作一致性

为保证可操作性，以下动作被保留：

- OLED 初始化前等待 800 ms。
- MPU6050 软复位后等待 100 ms。
- DMP 初始化完成后才开启 EXTI9_5。
- 姿态控制仍在 IMU 外部中断内执行，而不是轮询或放入主循环。
- 控制频率保持 DMP 设定的 100 Hz。
- 超声波连续测 3 次，每次结束等待 100 ms。
- 蓝牙命令仍是单字节中断接收。
- 转向、速度给定仍按“每控制周期渐变”的方式变化，不是直接跳到最大值。

为适配 HAL 做了两点不改变外部动作的等价处理：

1. 原标准库使用阻塞轮询 ECHO。本工程仍阻塞轮询，只把微秒延时换成 DWT 周期计数，把 TIM3 周期设为 65535，避免 1 ms 溢出造成距离错误。
2. 原标准库 OLED 使用 GPIO 位操作。本工程使用同等引脚和相同时序内容的硬件 I2C1；外部显示结果不变，CPU 轮询更少。

## 10. 编译与烧录

### 10.1 VS Code

1. 用 VS Code 打开工程目录。
2. 安装推荐扩展。
3. 运行任务 `CMake: Configure 370`。
4. 运行任务 `CMake: Build 370`。
5. 连接 ST-LINK，运行任务 `Flash: ST-LINK 370`。

### 10.2 命令行

```powershell
cmake --preset debug-370
cmake --build --preset build-370
```

CMake 后处理会自动生成 HEX 和 BIN。

### 10.3 内存检查

本次交叉编译结果：

| 车型 | Flash | RAM |
| --- | --- | --- |
| 370 | 36792 B，56.14% | 2576 B，12.58% |
| 520 | 36816 B，56.18% | 2576 B，12.58% |

## 11. 故障排查

| 现象 | 检查方向 |
| --- | --- |
| 编译找不到 `arm-none-eabi-gcc` | 把 CubeCLT GNU-tools-for-STM32/bin 加入 PATH |
| CubeMX 无法生成 | 确认安装 FW_F1 V1.8.7，并选择 CMake Toolchain |
| OLED 不显示 | 检查 PB8/PB9 重映射、0x78 地址、3.3 V 和上拉 |
| MPU6050 初始化失败 | 检查 PB3/PB4 接线、供电、AD0 地址和 SWD 保留 |
| 串口没反应 | 检查 9600 bps、PB10 接蓝牙 RX、PB11 接蓝牙 TX |
| 电机反转 | 交换该电机两个方向脚或调整 `Motor_Load()` 中高低电平 |
| 小车倒向一侧 | 先架空车轮，再按资料包的机械中值与 PID 教程调整 |
| 超声波距离跳变 | 检查 5 V 供电、回波接线、障碍物角度和 3 次平均结果 |

不同店铺和批次的 520 电机极性可能不同。资料包明确要求：若极性相反，应把 `Load()` 中 `moto1`、`moto2` 两处判断方向同时取反。本工程对应函数名为 `Motor_Load()`。

## 12. 交付验证结果

本次交付已完成以下验证：

| 验证项 | 结果 |
| --- | --- |
| CubeMX 工程读取 | STM32CubeMX 6.19 成功加载 `STM32BalanceCar.ioc`，识别 STM32F103C8Tx 和 FW_F1 V1.8.7 |
| CubeMX 工具链 | Project Manager 接受 CMake Toolchain |
| 370 干净编译 | 从无 CMake 缓存目录完成配置和链接 |
| 520 干净编译 | 从无 CMake 缓存目录完成配置和链接 |
| 370 Flash/RAM | 36792 B / 2576 B |
| 520 Flash/RAM | 36816 B / 2576 B |
| 固件后处理 | ELF、HEX、BIN、MAP 均成功生成 |
| PDF 渲染 | A4 页面、中文嵌入、表格与分页已逐页检查 |

实车行为仍受机械中值、编码器方向、电机批次极性、电池电压和传感器安装方向影响。交付代码已在算法参数、中断触发方式和动作顺序上与资料包最终工程对齐，但没有连接用户实物进行电机旋转和平衡闭环测试。首次上电必须架空车轮，并先核对蓝牙方向、两轮转向和 MPU6050 俯仰正负方向。

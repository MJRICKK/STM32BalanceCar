# STM32 平衡小车 CubeMX + VS Code 工程

这是根据资料包“标准库/370 电机”最终工程重新组织的 HAL 工程，并保留资料包中 520 电机工程的差异参数。默认生成 370 固件；切换 520 只需选择 `debug-520` 预设。

## 已经实现

- STM32CubeMX 工程文件：`STM32BalanceCar.ioc`
- VS Code + CMake + Ninja 工程
- 370、520 双配置，共用原有引脚
- MPU6050 原始数据与 InvenSense DMP 姿态解算
- 编码器、速度环 PI、直立环 PD、转向环
- 双电机方向与 10 kHz PWM
- HC-SR04 三次平均测距，每次间隔 100 ms
- SSD1306 OLED：姿态、距离、速度显示
- USART3 蓝牙指令：`0x00` 刹车、`0x05` 前进、`0x01` 后退、`0x03` 右转、`0x07` 左转
- 倾角超过 60 度时停机并清除速度积分

## 构建

需要 `arm-none-eabi-gcc`、CMake、Ninja。资料包配套电脑已安装 STM32CubeCLT。

```powershell
cmake --preset debug-370
cmake --build --preset build-370
```

520 版本：

```powershell
cmake --preset debug-520
cmake --build --preset build-520
```

输出文件：

```text
build/debug-370/STM32_BalanceCar_370.hex
build/debug-370/STM32_BalanceCar_370.bin
build/debug-520/STM32_BalanceCar_520.hex
build/debug-520/STM32_BalanceCar_520.bin
```

本次已交叉编译通过的固件也预先放在 `firmware/370` 和 `firmware/520`，包含 ELF、HEX、BIN、MAP 和校验值。

## 关键行为

控制算法在原 MPU6050 中断回调内执行。DMP 输出频率为 100 Hz，因此每个控制周期为 10 ms。主循环只负责三次平均测距和 OLED 显示，不会改变原工程的 `PB5` 中断控制结构。

资料包中的旧 HAL 示例与最终标准库在蓝牙方向、测距方式、PID 极性和变量映射上存在差异。本工程以最终标准库为功能基准，详细对照见 `docs/PROJECT_GUIDE.md`。

## 重要文件

- `STM32BalanceCar.ioc`：CubeMX 引脚、时钟和片内外设配置
- `Core/`：CubeMX 外设初始化与中断入口
- `BSP/`：OLED、MPU6050、电机、编码器、超声波、蓝牙和控制算法
- `ThirdParty/InvenSense/`：MPU6050 DMP 固件及驱动
- `CMakeLists.txt`：VS Code/CMake 构建入口
- `docs/PROJECT_GUIDE.md`：完整配置、文件、调用关系和 API 说明

上电前请先架空车轮。不同店铺、批次或安装方向的电机极性可能相反；如果车轮方向与预期相反，把 `BSP/Src/motor.c` 中 `Motor_Load()` 对应的两个方向脚交换即可。520 车型尤其需要核对极性。

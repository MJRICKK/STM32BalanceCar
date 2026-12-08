cmake_minimum_required(VERSION 3.22)

project(STM32_BalanceCar LANGUAGES C ASM)

set(CAR_VARIANT "370" CACHE STRING "Motor profile: 370 or 520")
set_property(CACHE CAR_VARIANT PROPERTY STRINGS 370 520)

if(NOT CAR_VARIANT STREQUAL "370" AND NOT CAR_VARIANT STREQUAL "520")
    message(FATAL_ERROR "CAR_VARIANT must be 370 or 520")
endif()

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

add_executable(${PROJECT_NAME}
    Core/Src/main.c
    Core/Src/gpio.c
    Core/Src/i2c.c
    Core/Src/tim.c
    Core/Src/usart.c
    Core/Src/stm32f1xx_it.c
    Core/Src/stm32f1xx_hal_msp.c
    Core/Src/system_stm32f1xx.c

    BSP/Src/balance.c
    BSP/Src/bluetooth.c
    BSP/Src/encoder.c
    BSP/Src/IIC.c
    BSP/Src/motor.c
    BSP/Src/mpu6050.c
    BSP/Src/oled.c
    BSP/Src/ultrasonic.c

    ThirdParty/InvenSense/inv_mpu.c
    ThirdParty/InvenSense/inv_mpu_dmp_motion_driver.c

    Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal.c
    Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_cortex.c
    Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_dma.c
    Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_exti.c
    Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_flash.c
    Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_flash_ex.c
    Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_gpio.c
    Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_gpio_ex.c
    Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_i2c.c
    Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_pwr.c
    Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_rcc.c
    Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_rcc_ex.c
    Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_tim.c
    Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_tim_ex.c
    Drivers/STM32F1xx_HAL_Driver/Src/stm32f1xx_hal_uart.c

    startup_stm32f103xb.s
)

target_include_directories(${PROJECT_NAME} PRIVATE
    Core/Inc
    BSP/Inc
    ThirdParty/InvenSense
    Drivers/STM32F1xx_HAL_Driver/Inc
    Drivers/STM32F1xx_HAL_Driver/Inc/Legacy
    Drivers/CMSIS/Device/ST/STM32F1xx/Include
    Drivers/CMSIS/Include
)

target_compile_definitions(${PROJECT_NAME} PRIVATE
    USE_HAL_DRIVER
    STM32F103xB
    CAR_VARIANT=${CAR_VARIANT}
)

target_compile_options(${PROJECT_NAME} PRIVATE
    -mcpu=cortex-m3
    -mthumb
    -mfloat-abi=soft
    -O2
    -g3
    -ffunction-sections
    -fdata-sections
    -Wall
    -Wextra
    -Wno-missing-braces
)

target_link_options(${PROJECT_NAME} PRIVATE
    -mcpu=cortex-m3
    -mthumb
    -mfloat-abi=soft
    -T${CMAKE_SOURCE_DIR}/STM32F103C8Tx_FLASH.ld
    --specs=nano.specs
    --specs=nosys.specs
    -Wl,--gc-sections
    -Wl,-Map=${PROJECT_NAME}.map
    -Wl,--print-memory-usage
    -Wl,--no-warn-rwx-segments
)

target_link_libraries(${PROJECT_NAME} PRIVATE m)

set_source_files_properties(
    ThirdParty/InvenSense/inv_mpu.c
    ThirdParty/InvenSense/inv_mpu_dmp_motion_driver.c
    PROPERTIES COMPILE_OPTIONS
    "-Wno-unused-parameter;-Wno-maybe-uninitialized;-Wno-sign-compare"
)

set_target_properties(${PROJECT_NAME} PROPERTIES
    OUTPUT_NAME "STM32_BalanceCar_${CAR_VARIANT}"
)

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O ihex
            $<TARGET_FILE:${PROJECT_NAME}>
            ${CMAKE_BINARY_DIR}/STM32_BalanceCar_${CAR_VARIANT}.hex
    COMMAND ${CMAKE_OBJCOPY} -O binary -S
            $<TARGET_FILE:${PROJECT_NAME}>
            ${CMAKE_BINARY_DIR}/STM32_BalanceCar_${CAR_VARIANT}.bin
    COMMENT "生成 HEX/BIN 固件"
)

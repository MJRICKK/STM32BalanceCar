/**
 * @file    oled.h
 * @brief   SSD1306 128x64 OLED 显示接口（硬件 I2C1）。
 */
#ifndef OLED_H
#define OLED_H

#include "main.h"

#define OLED_WIDTH       128U
#define OLED_HEIGHT      64U
#define OLED_CMD         0x00U
#define OLED_DATA        0x40U

/** 复位并初始化 SSD1306。 */
void OLED_Init(void);
/** 清空整个显存。 */
void OLED_Clear(void);
/** 打开 OLED 电荷泵和显示。 */
void OLED_DisplayOn(void);
/** 关闭电荷泵和显示。 */
void OLED_DisplayOff(void);
/** 设置页地址和列地址。 */
void OLED_SetPos(uint8_t x, uint8_t page);
/** 在指定像素列和页位置显示一个 ASCII 字符。 */
void OLED_ShowChar(uint8_t x, uint8_t page, uint8_t chr, uint8_t char_size);
/** 在指定像素列和页位置显示字符串。 */
void OLED_ShowString(uint8_t x, uint8_t page, uint8_t *text, uint8_t char_size);
/** 显示无符号十进制整数。 */
void OLED_ShowNumber(uint8_t x, uint8_t page, uint32_t number,
                     uint8_t length, uint8_t char_size);
/** 显示单个 16x16 中文字模。 */
void OLED_ShowChinese(uint8_t x, uint8_t page, uint8_t index);
/** 以 12 号字显示最多 4 位小数的有符号浮点数。 */
void OLED_Float(uint8_t page, uint8_t x, float value, uint8_t decimals);
/** 以 6x8 字模和三位数字显示有符号整数。 */
void OLED_Num3(uint8_t x, uint8_t page, int number);
/** 绘制单色位图。 */
void OLED_DrawBmp(uint8_t x0, uint8_t page0, uint8_t width,
                  uint8_t pages, const uint8_t *bmp);

#endif

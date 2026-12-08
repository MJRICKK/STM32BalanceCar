/**
 * @file    oled.c
 * @brief   SSD1306 OLED 驱动。
 *
 * 原工程使用 PB8/PB9、从地址 0x78、命令/数据控制字 0x00/0x40。
 * 本实现改用 CubeMX 配置的硬件 I2C1，显存布局和显示字模保持不变。
 */
#include "oled.h"
#include "i2c.h"
#include "oledfont.h"

#define OLED_I2C_ADDR  (0x78U)

static const uint8_t oled_init_cmds[] = {
    0xAE, 0x00, 0x10, 0x40, 0xB0, 0x81, 0xFF, 0xA1, 0xA6,
    0xA8, 0x3F, 0xC8, 0xD3, 0x00, 0xD5, 0x80, 0xD8, 0x05,
    0xD9, 0xF1, 0xDA, 0x12, 0xD8, 0x30, 0x8D, 0x14, 0xAF
};

/**
 * @brief 向 OLED 发送一条命令。
 */
static void oled_write_command(uint8_t command)
{
    (void)HAL_I2C_Mem_Write(&hi2c1, OLED_I2C_ADDR, OLED_CMD,
                            I2C_MEMADD_SIZE_8BIT, &command, 1U, 0x100U);
}

/**
 * @brief 向 OLED 发送一个显存字节。
 */
static void oled_write_data(uint8_t data)
{
    (void)HAL_I2C_Mem_Write(&hi2c1, OLED_I2C_ADDR, OLED_DATA,
                            I2C_MEMADD_SIZE_8BIT, &data, 1U, 0x100U);
}

/**
 * @brief 初始化 SSD1306。
 *
 * 保留原工程上电后 800 ms 等待，使 OLED 电源和复位完成。
 */
void OLED_Init(void)
{
    uint32_t index;

    HAL_Delay(800U);
    for (index = 0U; index < sizeof(oled_init_cmds); index++)
    {
        oled_write_command(oled_init_cmds[index]);
    }
}

/**
 * @brief 把 8 页、每页 128 列全部写零。
 */
void OLED_Clear(void)
{
    uint8_t page;
    uint8_t column;

    for (page = 0U; page < 8U; page++)
    {
        OLED_SetPos(0U, page);
        for (column = 0U; column < OLED_WIDTH; column++)
        {
            oled_write_data(0x00U);
        }
    }
}

/**
 * @brief 打开 SSD1306 内部升压和显示面板。
 */
void OLED_DisplayOn(void)
{
    oled_write_command(0x8DU);
    oled_write_command(0x14U);
    oled_write_command(0xAFU);
}

/**
 * @brief 关闭显示面板和内部升压。
 */
void OLED_DisplayOff(void)
{
    oled_write_command(0x8DU);
    oled_write_command(0x10U);
    oled_write_command(0xAEU);
}

/**
 * @brief 设置显示地址到像素列 x、页 page。
 */
void OLED_SetPos(uint8_t x, uint8_t page)
{
    oled_write_command((uint8_t)(0xB0U + page));
    oled_write_command((uint8_t)(((x & 0xF0U) >> 4U) | 0x10U));
    oled_write_command((uint8_t)(x & 0x0FU));
}

/**
 * @brief 显示一个 ASCII 字符；12 号字使用 6x8 字模，16 号字使用 8x16 字模。
 */
void OLED_ShowChar(uint8_t x, uint8_t page, uint8_t chr, uint8_t char_size)
{
    uint8_t index;
    uint8_t glyph = (uint8_t)(chr - (uint8_t)' ');

    if (x >= OLED_WIDTH)
    {
        x = 0U;
        page = (uint8_t)(page + 2U);
    }

    if (char_size == 16U)
    {
        OLED_SetPos(x, page);
        for (index = 0U; index < 8U; index++)
        {
            oled_write_data(F8X16[(uint16_t)glyph * 16U + index]);
        }
        OLED_SetPos(x, (uint8_t)(page + 1U));
        for (index = 0U; index < 8U; index++)
        {
            oled_write_data(F8X16[(uint16_t)glyph * 16U + index + 8U]);
        }
    }
    else
    {
        OLED_SetPos(x, page);
        for (index = 0U; index < 6U; index++)
        {
            oled_write_data(F6x8[glyph][index]);
        }
    }
}

/**
 * @brief 逐字符显示以 '\0' 结尾的 ASCII 字符串，超过右边界自动换行。
 */
void OLED_ShowString(uint8_t x, uint8_t page, uint8_t *text, uint8_t char_size)
{
    while (*text != 0U)
    {
        OLED_ShowChar(x, page, *text, char_size);
        x = (uint8_t)(x + 8U);
        if (x > 120U)
        {
            x = 0U;
            page = (uint8_t)(page + 2U);
        }
        text++;
    }
}

/**
 * @brief 计算 m 的 n 次方，供十进制逐位拆分。
 */
static uint32_t oled_pow(uint8_t m, uint8_t n)
{
    uint32_t result = 1U;
    while (n-- > 0U)
    {
        result *= m;
    }
    return result;
}

/**
 * @brief 显示定长无符号十进制数，前导零替换为空格。
 */
void OLED_ShowNumber(uint8_t x, uint8_t page, uint32_t number,
                     uint8_t length, uint8_t char_size)
{
    uint8_t position;
    uint8_t digit;
    uint8_t started = 0U;

    for (position = 0U; position < length; position++)
    {
        digit = (uint8_t)((number /
                oled_pow(10U, (uint8_t)(length - position - 1U))) % 10U);
        if ((started == 0U) && (position < (uint8_t)(length - 1U)) &&
            (digit == 0U))
        {
            OLED_ShowChar((uint8_t)(x + (char_size / 2U) * position),
                          page, (uint8_t)' ', char_size);
            continue;
        }
        started = 1U;
        OLED_ShowChar((uint8_t)(x + (char_size / 2U) * position),
                      page, (uint8_t)('0' + digit), char_size);
    }
}

/**
 * @brief 显示 Hzk 字库中的一个 16x16 汉字。
 */
void OLED_ShowChinese(uint8_t x, uint8_t page, uint8_t index)
{
    uint8_t offset;

    OLED_SetPos(x, page);
    for (offset = 0U; offset < 16U; offset++)
    {
        oled_write_data(Hzk[index * 2U][offset]);
    }
    OLED_SetPos(x, (uint8_t)(page + 1U));
    for (offset = 0U; offset < 16U; offset++)
    {
        oled_write_data(Hzk[index * 2U + 1U][offset]);
    }
}

/**
 * @brief 用 6x8 字模显示一个 ASCII 字符。
 */
static void oled_write_ascii_at(uint8_t x, uint8_t page, uint8_t ascii)
{
    uint8_t index;
    OLED_SetPos((uint8_t)(x * 6U), page);
    for (index = 0U; index < 6U; index++)
    {
        oled_write_data(F6x8[ascii][index]);
    }
}

/**
 * @brief 显示有符号三位整数，保留原工程的加号、减号和三位数字布局。
 */
void OLED_Num3(uint8_t x, uint8_t page, int number)
{
    uint8_t negative = (number < 0) ? 1U : 0U;
    unsigned int magnitude = (number < 0) ?
                             (unsigned int)(-number) : (unsigned int)number;

    oled_write_ascii_at(x, page, negative ? 13U : 11U);
    oled_write_ascii_at((uint8_t)(x + 3U), page, (uint8_t)(magnitude % 10U + 16U));
    oled_write_ascii_at((uint8_t)(x + 2U), page,
                        (uint8_t)((magnitude / 10U) % 10U + 16U));
    oled_write_ascii_at((uint8_t)(x + 1U), page,
                        (uint8_t)((magnitude / 100U) % 10U + 16U));
}

/**
 * @brief 用 12 号 ASCII 字模显示有符号浮点数。
 *
 * 参数保持原工程顺序：page 为页地址，x 为像素列，decimals 为小数位数。
 */
void OLED_Float(uint8_t page, uint8_t x, float value, uint8_t decimals)
{
    char text[24];
    uint32_t scale = 1U;
    uint32_t scaled;
    uint32_t integer_part;
    uint32_t fraction_part;
    uint32_t divisor;
    uint8_t pos = 0U;
    uint8_t digit;
    uint8_t started = 0U;
    uint8_t index;

    if (decimals > 4U)
    {
        decimals = 4U;
    }
    for (index = 0U; index < decimals; index++)
    {
        scale *= 10U;
    }

    if (value < 0.0f)
    {
        text[pos++] = '-';
        value = -value;
    }
    scaled = (uint32_t)(value * (float)scale + 0.5f);
    integer_part = scaled / scale;
    fraction_part = scaled % scale;

    divisor = 1U;
    while ((integer_part / divisor) >= 10U)
    {
        divisor *= 10U;
    }

    while (divisor > 0U)
    {
        digit = (uint8_t)((integer_part / divisor) % 10U);
        if ((started == 0U) && (digit == 0U) && (divisor > 1U) &&
            (divisor != scale))
        {
            text[pos++] = ' ';
        }
        else
        {
            text[pos++] = (char)('0' + digit);
            started = 1U;
        }
        divisor /= 10U;
    }

    if (decimals > 0U)
    {
        text[pos++] = '.';
        divisor = scale / 10U;
        while (divisor > 0U)
        {
            text[pos++] = (char)('0' + (fraction_part / divisor) % 10U);
            divisor /= 10U;
        }
    }
    text[pos] = '\0';
    OLED_ShowString(x, page, (uint8_t *)text, 12U);
}

/**
 * @brief 绘制按页组织的单色位图。
 */
void OLED_DrawBmp(uint8_t x0, uint8_t page0, uint8_t width,
                  uint8_t pages, const uint8_t *bmp)
{
    uint8_t row;
    uint8_t column;
    uint32_t index = 0U;

    for (row = 0U; row < pages; row++)
    {
        OLED_SetPos(x0, (uint8_t)(page0 + row));
        for (column = 0U; column < width; column++)
        {
            oled_write_data(bmp[index++]);
        }
    }
}

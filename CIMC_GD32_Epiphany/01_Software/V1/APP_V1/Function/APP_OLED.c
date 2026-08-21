#include "APP_OLED.h"

#include <string.h>

static void APP_OLED_CopyLine(char *line,
                              uint8_t max_chars,
                              const char *text)
{
    uint8_t index = 0U;

    if (text == 0)
    {
        text = "";
    }

    while ((index < max_chars) && (text[index] != '\0'))
    {
        line[index] = text[index];
        index++;
    }

    while (index < max_chars)
    {
        line[index] = ' ';
        index++;
    }

    line[max_chars] = '\0';
}

void APP_OLED_Init(void)
{
    OLED_Init();

    OLED_Clear();
    APP_OLED_ShowLine16(0U, "GD32 CIMC");
    APP_OLED_ShowLine16(1U, "OLED READY");
    OLED_Refresh();
}

void APP_OLED_Clear(void)
{
    OLED_Clear();
}

void APP_OLED_ShowLine8(uint8_t row, const char *text)
{
    char line[APP_OLED_LINE8_CHAR_COUNT + 1U];

    if (row >= APP_OLED_LINE8_COUNT)
    {
        return;
    }

    APP_OLED_CopyLine(line, APP_OLED_LINE8_CHAR_COUNT, text);
    OLED_ShowString(0U,
                    (u8)(row * 8U),
                    (u8 *)line,
                    8U);
}

void APP_OLED_ShowLine16(uint8_t row, const char *text)
{
    char line[APP_OLED_LINE16_CHAR_COUNT + 1U];

    if (row >= APP_OLED_LINE16_COUNT)
    {
        return;
    }

    APP_OLED_CopyLine(line, APP_OLED_LINE16_CHAR_COUNT, text);
    OLED_ShowString(0U,
                    (u8)(row * 16U),
                    (u8 *)line,
                    16U);
}

void APP_OLED_ShowNumber(uint8_t x,
                         uint8_t y,
                         uint32_t value,
                         uint8_t digits,
                         uint8_t size)
{
    uint8_t char_width;

    if ((x >= APP_OLED_WIDTH) ||
        (y >= APP_OLED_HEIGHT) ||
        (digits == 0U))
    {
        return;
    }

    if ((size != 8U) &&
        (size != 12U) &&
        (size != 16U) &&
        (size != 24U))
    {
        return;
    }

    char_width = (size == 8U) ? 6U : (uint8_t)(size / 2U);
    if (((uint16_t)y + (uint16_t)size > (uint16_t)APP_OLED_HEIGHT) ||
        ((uint16_t)x + ((uint16_t)digits * char_width) >
         (uint16_t)APP_OLED_WIDTH))
    {
        return;
    }

    OLED_ShowNum((u8)x, (u8)y, (u32)value, (u8)digits, (u8)size);
}

void APP_OLED_Refresh(void)
{
    OLED_Refresh();
}

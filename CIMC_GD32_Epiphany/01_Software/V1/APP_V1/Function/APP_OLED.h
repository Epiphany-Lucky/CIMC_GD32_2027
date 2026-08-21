#ifndef __APP_OLED_H
#define __APP_OLED_H

#include "OLED.h"

/* SSD1306 128x32 屏幕的应用层显示尺寸。 */
#define APP_OLED_WIDTH              128U
#define APP_OLED_HEIGHT             32U
#define APP_OLED_LINE8_COUNT        4U
#define APP_OLED_LINE16_COUNT       2U
#define APP_OLED_LINE8_CHAR_COUNT   21U
#define APP_OLED_LINE16_CHAR_COUNT  16U

/* 初始化 OLED，并显示一页固定启动信息。 */
void APP_OLED_Init(void);

/* 清空 OLED 显存并立即刷新到屏幕。 */
void APP_OLED_Clear(void);

/* 按 6x8 字体显示一行 ASCII 文本，行号范围为 0~3。 */
void APP_OLED_ShowLine8(uint8_t row, const char *text);

/* 按 8x16 字体显示一行 ASCII 文本，行号范围为 0~1。 */
void APP_OLED_ShowLine16(uint8_t row, const char *text);

/* 在指定像素坐标显示无符号整数，不自动刷新。 */
void APP_OLED_ShowNumber(uint8_t x,
                         uint8_t y,
                         uint32_t value,
                         uint8_t digits,
                         uint8_t size);

/* 将当前显存提交到 OLED。 */
void APP_OLED_Refresh(void);

#endif /* __APP_OLED_H */

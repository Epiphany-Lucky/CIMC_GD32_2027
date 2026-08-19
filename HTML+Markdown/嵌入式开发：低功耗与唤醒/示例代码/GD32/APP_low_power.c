#include "APP_low_power.h"

#define APP_LOW_POWER_RTC_SECONDS  5U

static uint8_t low_power_mode = 0U;

/*
 * 放置位置：081501/APP/Function/APP_low_power.c
 * 工程中的 Key_Stat() 负责扫描 PE7-PE11；本任务只消费 Key_Value 事件。
 */
void low_power_task(void)
{
    uint16_t key;

    if (Key_Value == 0U)
        return;

    key = Key_Value;
    Key_Value = 0U;

    my_printf(USART0, "key=%u\r\n", key);

    /* FUN_KEY1 对应事件 1：每按一次切换一种模式。 */
    if (key != 1U)
        return;

    low_power_mode++;
    if (low_power_mode > 3U)
        low_power_mode = 1U;

    my_printf(USART0,
              "low power mode: %u\r\n",
              low_power_mode);

    if (low_power_mode == 1U)
        sleep_mode1(APP_LOW_POWER_RTC_SECONDS);
    else if (low_power_mode == 2U)
        sleep_mode2(APP_LOW_POWER_RTC_SECONDS);
    else
        sleep_mode3(APP_LOW_POWER_RTC_SECONDS);
}

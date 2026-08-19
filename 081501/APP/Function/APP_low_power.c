#include "APP_low_power.h"
static uint8_t low_power_mode = 0;
#include "APP_low_power.h"

#define APP_LOW_POWER_RTC_SECONDS  5

void low_power_task(void)
{
    uint16_t key;

    if(Key_Value == 0)
    {
        return;
    }

    key = Key_Value;
    Key_Value = 0;

    my_printf(USART0, "%d\r\n", key);

    if(key == 1)
    {
        low_power_mode++;

        if(low_power_mode > 3)
        {
            low_power_mode = 1;
        }

        my_printf(USART0, "low power mode: %d\r\n", low_power_mode);

        if(low_power_mode == 1)
        {
            sleep_mode1(APP_LOW_POWER_RTC_SECONDS);
        }
        else if(low_power_mode == 2)
        {
            sleep_mode2(APP_LOW_POWER_RTC_SECONDS);
        }
        else if(low_power_mode == 3)
        {
            sleep_mode3(APP_LOW_POWER_RTC_SECONDS);
        }
    }
}

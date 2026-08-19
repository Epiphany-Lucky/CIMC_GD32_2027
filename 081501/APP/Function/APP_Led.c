#include <APP_Led.h>

void led_task(void)
{
    ucLed[5] = 0;
    led_disp(ucLed);
}

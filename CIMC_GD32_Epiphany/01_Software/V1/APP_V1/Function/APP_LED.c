#include "APP_LED.h"

void APP_LED_Task(void)
{
    static uint8_t phase = 0U;

    phase = (uint8_t)!phase;
    ucLed[0] = phase;
    led_disp(ucLed);
}

#include "LED.h"

uint8_t ucLed[6] = {0,0,0,0,0,0};

void LED_Init(void)
{
    rcu_periph_clock_enable(RCU_GPIOD);
    gpio_mode_set(GPIOD, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, GPIO_PIN_10|GPIO_PIN_11|GPIO_PIN_12|GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15);
    gpio_output_options_set(GPIOD, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_10|GPIO_PIN_11|GPIO_PIN_12|GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15);
    gpio_bit_reset(GPIOD, GPIO_PIN_10|GPIO_PIN_11|GPIO_PIN_12|GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15);
}

void led_disp(uint8_t *ucLed)
{
    if (ucLed == 0)
    {
        return;
    }

    gpio_bit_write(GPIOD, GPIO_PIN_10, ucLed[0] ? SET : RESET);
    gpio_bit_write(GPIOD, GPIO_PIN_11, ucLed[1] ? SET : RESET);
    gpio_bit_write(GPIOD, GPIO_PIN_12, ucLed[2] ? SET : RESET);
    gpio_bit_write(GPIOD, GPIO_PIN_13, ucLed[3] ? SET : RESET);
    gpio_bit_write(GPIOD, GPIO_PIN_14, ucLed[4] ? SET : RESET);
    gpio_bit_write(GPIOD, GPIO_PIN_15, ucLed[5] ? SET : RESET);
}

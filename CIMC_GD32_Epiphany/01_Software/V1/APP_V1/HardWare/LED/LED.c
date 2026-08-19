#include "LED.h"

uint8_t ucLed[LED_COUNT] = {0U, 0U, 0U, 0U, 0U, 0U};

void LED_Init(void)
{
    /* Enable the GPIOD peripheral clock. */
    rcu_periph_clock_enable(RCU_GPIOD);

    /* Configure PD10~PD15 as push-pull outputs. */
    gpio_mode_set(LED_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, LED_GPIO_PINS);
    gpio_output_options_set(LED_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, LED_GPIO_PINS);

    /* Set a deterministic initial state: all LEDs off. */
    gpio_bit_reset(LED_GPIO_PORT, LED_GPIO_PINS);
}

void led_disp(uint8_t *led_state)
{
    if (0 == led_state){
        return;
    }

    gpio_bit_write(LED_GPIO_PORT, GPIO_PIN_10, led_state[0] ? SET : RESET);
    gpio_bit_write(LED_GPIO_PORT, GPIO_PIN_11, led_state[1] ? SET : RESET);
    gpio_bit_write(LED_GPIO_PORT, GPIO_PIN_12, led_state[2] ? SET : RESET);
    gpio_bit_write(LED_GPIO_PORT, GPIO_PIN_13, led_state[3] ? SET : RESET);
    gpio_bit_write(LED_GPIO_PORT, GPIO_PIN_14, led_state[4] ? SET : RESET);
    gpio_bit_write(LED_GPIO_PORT, GPIO_PIN_15, led_state[5] ? SET : RESET);
}

/****************************End*****************************/

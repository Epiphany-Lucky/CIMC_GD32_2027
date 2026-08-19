#include "KEY.h"

void Key_Init(void)
{
    /* Enable GPIOE for the five ordinary keys PE7~PE11. */
    rcu_periph_clock_enable(RCU_GPIOE);

    /* The course uses pull-up inputs and active-low keys. */
    gpio_mode_set(KEY_GPIO_PORT,
                  GPIO_MODE_INPUT,
                  GPIO_PUPD_PULLUP,
                  KEY_GPIO_PINS);
}

uint8_t key_is_pressed(uint8_t key_id)
{
    switch (key_id)
    {
    case KEY1_ID:
        return (uint8_t)(gpio_input_bit_get(KEY1_GPIO_PORT, KEY1_GPIO_PIN) == RESET);

    case KEY2_ID:
        return (uint8_t)(gpio_input_bit_get(KEY2_GPIO_PORT, KEY2_GPIO_PIN) == RESET);

    case KEY3_ID:
        return (uint8_t)(gpio_input_bit_get(KEY3_GPIO_PORT, KEY3_GPIO_PIN) == RESET);

    case KEY4_ID:
        return (uint8_t)(gpio_input_bit_get(KEY4_GPIO_PORT, KEY4_GPIO_PIN) == RESET);

    case KEY5_ID:
        return (uint8_t)(gpio_input_bit_get(KEY5_GPIO_PORT, KEY5_GPIO_PIN) == RESET);

    default:
        return 0U;
    }
}

uint8_t key_read_raw(void)
{
    uint8_t key_value = 0U;

    /* Keep the course mapping and checking order. KEY5 has the highest priority
       when multiple keys are pressed at the same time. */
    if (key_is_pressed(KEY1_ID))
    {
        key_value = KEY1_ID;
    }
    if (key_is_pressed(KEY2_ID))
    {
        key_value = KEY2_ID;
    }
    if (key_is_pressed(KEY3_ID))
    {
        key_value = KEY3_ID;
    }
    if (key_is_pressed(KEY4_ID))
    {
        key_value = KEY4_ID;
    }
    if (key_is_pressed(KEY5_ID))
    {
        key_value = KEY5_ID;
    }

    return key_value;
}

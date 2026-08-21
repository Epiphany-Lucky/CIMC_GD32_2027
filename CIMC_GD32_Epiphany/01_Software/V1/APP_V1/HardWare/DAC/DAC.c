#include "DAC.h"

void DAC_PA4_Init(void)
{
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_DAC);

    gpio_mode_set(GPIOA,
                  GPIO_MODE_ANALOG,
                  GPIO_PUPD_NONE,
                  GPIO_PIN_4);

    dac_trigger_disable(DAC0, DAC_OUT0);
    dac_output_buffer_enable(DAC0, DAC_OUT0);
    dac_enable(DAC0, DAC_OUT0);
    dac_data_set(DAC0, DAC_OUT0, DAC_ALIGN_12B_R, 0U);
}

void DAC_PA4_SetValue(uint16_t value)
{
    if (value > DAC_12BIT_MAX_VALUE)
    {
        value = DAC_12BIT_MAX_VALUE;
    }

    dac_data_set(DAC0, DAC_OUT0, DAC_ALIGN_12B_R, value);
}

uint16_t DAC_PA4_GetValue(void)
{
    return dac_output_value_get(DAC0, DAC_OUT0);
}

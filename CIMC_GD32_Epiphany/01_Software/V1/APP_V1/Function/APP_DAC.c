#include "APP_DAC.h"
#include "APP_ADC.h"

void APP_DAC_SetValue(uint16_t value)
{
    DAC_PA4_SetValue(value);
}

uint16_t APP_DAC_GetValue(void)
{
    return DAC_PA4_GetValue();
}

uint16_t APP_DAC_GetReadbackValue(void)
{
    return ADC_GetDACReadbackValue();
}

float APP_DAC_GetReadbackVoltage(void)
{
    return APP_ADC_CodeToVoltage(APP_DAC_GetReadbackValue());
}

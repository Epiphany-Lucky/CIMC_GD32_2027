#include "APP_ADC.h"

uint16_t APP_ADC_GetPC0Value(void)
{
    return ADC_GetPC0Value();
}

float APP_ADC_CodeToVoltage(uint16_t adc_code)
{
    if (adc_code > ADC_12BIT_MAX_VALUE)
    {
        adc_code = ADC_12BIT_MAX_VALUE;
    }

    return ((float)adc_code * ADC_REFERENCE_VOLTAGE) /
           (float)ADC_12BIT_MAX_VALUE;
}

float APP_ADC_GetPC0Voltage(void)
{
    return APP_ADC_CodeToVoltage(APP_ADC_GetPC0Value());
}

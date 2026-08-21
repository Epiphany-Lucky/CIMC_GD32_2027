#ifndef __APP_ADC_H
#define __APP_ADC_H

#include "ADC.h"

#define ADC_REFERENCE_VOLTAGE  3.3f
#define ADC_12BIT_MAX_VALUE    4095U

/* 获取板载 PC0 ADC 的原始编码。 */
uint16_t APP_ADC_GetPC0Value(void);

/* 将 12 位 ADC 编码换算为伏特。 */
float APP_ADC_CodeToVoltage(uint16_t adc_code);
float APP_ADC_GetPC0Voltage(void);

#endif /* __APP_ADC_H */

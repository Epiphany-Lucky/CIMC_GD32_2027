#ifndef __APP_ADDA_H
#define __APP_ADDA_H

#include "HeaderFiles.h"

#define DAC_LUT_LEN  100U

extern uint16_t PA4_OUT;
extern uint32_t period_ms;

void ADC_PC0_Task(void);
void ADC_PC1_Task(void);
void DAC_PA4_SetValue(uint16_t value);

#endif

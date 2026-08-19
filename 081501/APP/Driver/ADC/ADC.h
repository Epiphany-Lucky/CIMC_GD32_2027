#ifndef __ADC_H
#define __ADC_H


#include "HeaderFiles.h"

void ADC_DMA_Init(void);
void ADC_Sampling_Init(void);
float DMA_To_Voltage(void);//0-3.3v
void DAC_PA4_Init(void);
void ADC_PC1_Init(void);

extern uint16_t adc_value;
extern uint16_t  adc_pc1_value;
extern float raw;
extern uint32_t period_ms ;


#endif

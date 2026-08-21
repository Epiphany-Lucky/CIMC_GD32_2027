#ifndef __ADC_H
#define __ADC_H

#include "HeaderFiles.h"

/* 初始化板载 PC0/ADC0，以及可选 PA4->PC1 DAC 回读、DMA1 和 TIMER3。 */
void ADC_Init(void);

/* 与 ADDA 课件兼容的初始化入口。 */
void ADC_Sampling_Init(void);

/* 读取板载 PC0/ADC0 最近一次采样编码。 */
uint16_t ADC_GetPC0Value(void);

/* 读取 PA4 外接到 PC1 后的 DAC 回读编码。 */
uint16_t ADC_GetDACReadbackValue(void);

#endif /* __ADC_H */

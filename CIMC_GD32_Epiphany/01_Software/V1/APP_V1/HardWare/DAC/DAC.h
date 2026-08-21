#ifndef __DAC_H
#define __DAC_H

#include "HeaderFiles.h"

#define DAC_12BIT_MAX_VALUE    4095U

/* 初始化 PA4 对应的 DAC0_OUT0。 */
void DAC_PA4_Init(void);

/* 向 PA4 输出 12 位 DAC 编码。 */
void DAC_PA4_SetValue(uint16_t value);

/* 读取 PA4 当前 DAC 输出编码。 */
uint16_t DAC_PA4_GetValue(void);

#endif /* __DAC_H */

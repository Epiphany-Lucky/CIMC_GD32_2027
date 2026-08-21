#ifndef __APP_DAC_H
#define __APP_DAC_H

#include "DAC.h"

/* 应用层 DAC 固定值输出封装。 */
void APP_DAC_SetValue(uint16_t value);
uint16_t APP_DAC_GetValue(void);

/* PA4 外接到 PC1 后，读取 DAC 回采编码和伏特值。 */
uint16_t APP_DAC_GetReadbackValue(void);
float APP_DAC_GetReadbackVoltage(void);

#endif /* __APP_DAC_H */

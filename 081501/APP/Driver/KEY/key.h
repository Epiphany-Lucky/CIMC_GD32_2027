#ifndef __KEY_H
#define __KEY_H

#include "HeaderFiles.h"

#define KEY_SCAN_PERIOD_MS       10U  //按键检测任务每10ms运行一次
#define KEY_DEBOUNCE_MS          30U  //电平连续稳定30ms后才确认变化
#define KEY_SHORT_PRESS_MS      300U  //按住不超过300ms判定为短按
#define KEY_LONG_PRESS_MS      1000U  //按住达到1000ms判定为长按
#define KEY_DOUBLE_GAP_MS       350U  //两次短按的最大间隔时间

void Key_Init(void);
uint16_t Key_Detect(void);
extern volatile uint16_t Key_Value;
void Key_Stat(void);
void Key6_ExtiInit(void);
extern volatile uint8_t Key6_Exti_Flag;


#endif

#ifndef __LED_H
#define __LED_H


#include "HeaderFiles.h"

extern uint8_t ucLed[6];

void LED_Init(void);     // LED ≥ı ºªØ
void led_disp(uint8_t *ucLed);
void led_task(void);

#endif





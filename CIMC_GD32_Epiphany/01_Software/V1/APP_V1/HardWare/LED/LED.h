#ifndef __LED_H
#define __LED_H


#include "HeaderFiles.h"


#define LED_COUNT     6U
#define LED_GPIO_PORT GPIOD
#define LED_GPIO_PINS (GPIO_PIN_10 | GPIO_PIN_11 | GPIO_PIN_12 | \
                       GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15)

extern uint8_t ucLed[LED_COUNT]; // 1亮 0灭

void LED_Init(void); // LED 初始化
void led_disp(uint8_t *led_state);

#endif


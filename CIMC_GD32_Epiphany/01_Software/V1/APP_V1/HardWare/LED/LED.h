/************************************************************
 * 版权：2025CIMC Copyright。
 * 文件：led.h
 * 作者: Lingyu Meng
 * 平台: 2025CIMC IHD-V04
 * 版本: Lingyu Meng     2025/2/16     V0.01    original
************************************************************/
#ifndef __LED_H
#define __LED_H

/************************* 头文件 *************************/

#include "HeaderFiles.h"

/************************* 宏定义 *************************/

// LED 1~6: low level off, high level on
#define LED_COUNT       6U
#define LED_GPIO_PORT   GPIOD
#define LED_GPIO_PINS   (GPIO_PIN_10 | GPIO_PIN_11 | GPIO_PIN_12 | \
                         GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15)

#define LED1_OFF()      gpio_bit_reset(LED_GPIO_PORT, GPIO_PIN_10)
#define LED1_ON()       gpio_bit_set(LED_GPIO_PORT, GPIO_PIN_10)

#define LED2_OFF()      gpio_bit_reset(LED_GPIO_PORT, GPIO_PIN_11)
#define LED2_ON()       gpio_bit_set(LED_GPIO_PORT, GPIO_PIN_11)

#define LED3_OFF()      gpio_bit_reset(LED_GPIO_PORT, GPIO_PIN_12)
#define LED3_ON()       gpio_bit_set(LED_GPIO_PORT, GPIO_PIN_12)

#define LED4_OFF()      gpio_bit_reset(LED_GPIO_PORT, GPIO_PIN_13)
#define LED4_ON()       gpio_bit_set(LED_GPIO_PORT, GPIO_PIN_13)

#define LED5_OFF()      gpio_bit_reset(LED_GPIO_PORT, GPIO_PIN_14)
#define LED5_ON()       gpio_bit_set(LED_GPIO_PORT, GPIO_PIN_14)
#define LED6_OFF()      gpio_bit_reset(LED_GPIO_PORT, GPIO_PIN_15)
#define LED6_ON()       gpio_bit_set(LED_GPIO_PORT, GPIO_PIN_15)
 
/************************ 变量定义 ************************/


/************************ 函数定义 ************************/

extern uint8_t ucLed[LED_COUNT];

void LED_Init(void);     // LED 初始化
void led_disp(uint8_t *led_state);
void led_task(void);
				    
#endif


/****************************End*****************************/


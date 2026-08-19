#ifndef __KEY_H
#define __KEY_H

#include "HeaderFiles.h"

#define KEY_COUNT 5U

#define KEY1_ID 1U
#define KEY2_ID 2U
#define KEY3_ID 3U
#define KEY4_ID 4U
#define KEY5_ID 5U

#define KEY_GPIO_PORT GPIOE
#define KEY_GPIO_PINS (GPIO_PIN_7 | GPIO_PIN_8 | GPIO_PIN_9 | \
                      GPIO_PIN_10 | GPIO_PIN_11)

#define KEY1_GPIO_PORT KEY_GPIO_PORT
#define KEY1_GPIO_PIN  GPIO_PIN_7

#define KEY2_GPIO_PORT KEY_GPIO_PORT
#define KEY2_GPIO_PIN  GPIO_PIN_8

#define KEY3_GPIO_PORT KEY_GPIO_PORT
#define KEY3_GPIO_PIN  GPIO_PIN_9

#define KEY4_GPIO_PORT KEY_GPIO_PORT
#define KEY4_GPIO_PIN  GPIO_PIN_10

#define KEY5_GPIO_PORT KEY_GPIO_PORT
#define KEY5_GPIO_PIN  GPIO_PIN_11

/* Initialize KEY1~KEY5 on PE7~PE11 as pull-up inputs. */
void Key_Init(void);

/* Read the current raw key number: 0 means no key, 1~5 means KEY1~KEY5. */
uint8_t key_read_raw(void);

/* Return 1 when the specified key is pressed, otherwise return 0. */
uint8_t key_is_pressed(uint8_t key_id);

#endif /* __KEY_H */

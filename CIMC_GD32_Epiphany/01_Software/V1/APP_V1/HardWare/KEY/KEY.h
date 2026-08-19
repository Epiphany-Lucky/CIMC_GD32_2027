#ifndef __KEY_H
#define __KEY_H

#include "HeaderFiles.h"

#define KEY_COUNT 4U

#define KEY1_ID 1U
#define KEY2_ID 2U
#define KEY3_ID 3U
#define KEY4_ID 4U

#define KEY1_GPIO_PORT GPIOB
#define KEY1_GPIO_PIN  GPIO_PIN_0

#define KEY2_GPIO_PORT GPIOB
#define KEY2_GPIO_PIN  GPIO_PIN_1

#define KEY3_GPIO_PORT GPIOB
#define KEY3_GPIO_PIN  GPIO_PIN_2

#define KEY4_GPIO_PORT GPIOA
#define KEY4_GPIO_PIN  GPIO_PIN_0

#define KEY123_GPIO_PINS (KEY1_GPIO_PIN | KEY2_GPIO_PIN | KEY3_GPIO_PIN)

/* Initialize KEY1~KEY4 as pull-up inputs. */
void Key_Init(void);

/* Read the current raw key number: 0 means no key, 1~4 means KEY1~KEY4. */
uint8_t key_read_raw(void);

/* Return 1 when the specified key is pressed, otherwise return 0. */
uint8_t key_is_pressed(uint8_t key_id);

#endif /* __KEY_H */

#ifndef __APP_KEY_H
#define __APP_KEY_H

#include "KEY.h"

/* Set to 0 to use only consecutive-sample debounce. */
#define APP_KEY_ENABLE_ADVANCED_EVENTS 1U

#define APP_KEY_DEBOUNCE_SAMPLES 3U
#define APP_KEY_DEBOUNCE_MS       20U
#define APP_KEY_CLICK_MIN_MS      50U
#define APP_KEY_DOUBLE_GAP_MS     300U
#define APP_KEY_LONG_PRESS_MS     500U
#define APP_KEY_EVENT_QUEUE_SIZE  8U

#define APP_KEY_MASK1 (1U << (KEY1_ID - 1U))
#define APP_KEY_MASK2 (1U << (KEY2_ID - 1U))
#define APP_KEY_MASK3 (1U << (KEY3_ID - 1U))
#define APP_KEY_MASK4 (1U << (KEY4_ID - 1U))
#define APP_KEY_MASK5 (1U << (KEY5_ID - 1U))

typedef enum
{
    APP_KEY_STATE_RELEASED = 0U,
    APP_KEY_STATE_PRESSED = 1U
} APP_KEY_STATE_T;

typedef enum
{
    APP_KEY_EVENT_NONE = 0U,
    APP_KEY_EVENT_PRESS,
    APP_KEY_EVENT_RELEASE,
    APP_KEY_EVENT_CLICK,
    APP_KEY_EVENT_DOUBLE_CLICK,
    APP_KEY_EVENT_LONG_PRESS,
    APP_KEY_EVENT_COMBO
} APP_KEY_EVENT_TYPE_T;

typedef struct
{
    uint8_t key_id;
    uint8_t key_mask;
    uint8_t raw_pressed;
    uint8_t stable_pressed;
    uint8_t sample_count;
    uint8_t click_count;
    uint8_t long_reported;
    uint8_t combo_active;
    uint32_t raw_change_ms;
    uint32_t press_start_ms;
    uint32_t last_release_ms;
} APP_KEY_BUTTON_T;

typedef struct
{
    APP_KEY_EVENT_TYPE_T type;
    uint8_t key_id;
    uint8_t key_mask;
    uint8_t click_count;
} APP_KEY_EVENT_T;

void APP_Key_Init(void);
void APP_Key_Task(void);
uint8_t APP_Key_GetEvent(APP_KEY_EVENT_T *event);
void APP_Key_ClearEvents(void);

#endif /* __APP_KEY_H */

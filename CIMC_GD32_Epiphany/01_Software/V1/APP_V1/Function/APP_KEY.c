#include "APP_KEY.h"

static APP_KEY_BUTTON_T s_app_key_buttons[KEY_COUNT];
static APP_KEY_EVENT_T s_app_key_event_queue[APP_KEY_EVENT_QUEUE_SIZE];
static uint8_t s_app_key_event_head;
static uint8_t s_app_key_event_tail;
static uint8_t s_app_key_event_count;
#if APP_KEY_ENABLE_ADVANCED_EVENTS
static uint8_t s_app_key_combo_mask;
#endif

static void app_key_push_event(APP_KEY_EVENT_TYPE_T type,
                                uint8_t key_id,
                                uint8_t key_mask,
                                uint8_t click_count)
{
    APP_KEY_EVENT_T *event;

    if (s_app_key_event_count >= APP_KEY_EVENT_QUEUE_SIZE)
    {
        s_app_key_event_tail =
            (uint8_t)((s_app_key_event_tail + 1U) % APP_KEY_EVENT_QUEUE_SIZE);
        s_app_key_event_count--;
    }

    event = &s_app_key_event_queue[s_app_key_event_head];
    event->type = type;
    event->key_id = key_id;
    event->key_mask = key_mask;
    event->click_count = click_count;

    s_app_key_event_head =
        (uint8_t)((s_app_key_event_head + 1U) % APP_KEY_EVENT_QUEUE_SIZE);
    s_app_key_event_count++;
}

#if APP_KEY_ENABLE_ADVANCED_EVENTS

static uint8_t app_key_elapsed(uint32_t now_ms, uint32_t start_ms, uint32_t period_ms)
{
    return (uint8_t)(((uint32_t)(now_ms - start_ms) >= period_ms) ? 1U : 0U);
}

static uint8_t app_key_count_bits(uint8_t key_mask)
{
    uint8_t bit_count = 0U;

    while (key_mask != 0U)
    {
        bit_count += (uint8_t)(key_mask & 0x01U);
        key_mask >>= 1U;
    }

    return bit_count;
}

static uint8_t app_key_get_stable_mask(void)
{
    uint8_t i;
    uint8_t stable_mask = 0U;

    for (i = 0U; i < KEY_COUNT; i++)
    {
        if (s_app_key_buttons[i].stable_pressed != 0U)
        {
            stable_mask |= s_app_key_buttons[i].key_mask;
        }
    }

    return stable_mask;
}

static void app_key_flush_single_clicks(uint32_t now_ms)
{
    uint8_t i;

    for (i = 0U; i < KEY_COUNT; i++)
    {
        APP_KEY_BUTTON_T *button = &s_app_key_buttons[i];

        if ((button->click_count == 1U) &&
            (button->stable_pressed == APP_KEY_STATE_RELEASED) &&
            (app_key_elapsed(now_ms,
                             button->last_release_ms,
                             APP_KEY_DOUBLE_GAP_MS) != 0U))
        {
            app_key_push_event(APP_KEY_EVENT_CLICK,
                                button->key_id,
                                button->key_mask,
                                1U);
            button->click_count = 0U;
        }
    }
}

static void app_key_update_combo(void)
{
    uint8_t i;
    uint8_t stable_mask = app_key_get_stable_mask();

    if ((s_app_key_combo_mask == 0U) && (app_key_count_bits(stable_mask) >= 2U))
    {
        s_app_key_combo_mask = stable_mask;
        app_key_push_event(APP_KEY_EVENT_COMBO, 0U, stable_mask, 0U);

        for (i = 0U; i < KEY_COUNT; i++)
        {
            if ((stable_mask & s_app_key_buttons[i].key_mask) != 0U)
            {
                s_app_key_buttons[i].combo_active = 1U;
                s_app_key_buttons[i].click_count = 0U;
                s_app_key_buttons[i].long_reported = 1U;
            }
        }
    }
    else if ((s_app_key_combo_mask != 0U) &&
             ((stable_mask & s_app_key_combo_mask) == 0U))
    {
        s_app_key_combo_mask = 0U;

        for (i = 0U; i < KEY_COUNT; i++)
        {
            s_app_key_buttons[i].combo_active = 0U;
        }
    }
}

static void app_key_update_advanced_button(APP_KEY_BUTTON_T *button,
                                            uint32_t now_ms)
{
    uint8_t raw_pressed = key_is_pressed(button->key_id);

    if (raw_pressed != button->raw_pressed)
    {
        button->raw_pressed = raw_pressed;
        button->raw_change_ms = now_ms;
    }

    if ((raw_pressed != button->stable_pressed) &&
        (app_key_elapsed(now_ms,
                         button->raw_change_ms,
                         APP_KEY_DEBOUNCE_MS) != 0U))
    {
        button->stable_pressed = raw_pressed;

        if (raw_pressed != 0U)
        {
            button->press_start_ms = now_ms;
            button->long_reported = 0U;
            app_key_push_event(APP_KEY_EVENT_PRESS,
                                button->key_id,
                                button->key_mask,
                                0U);
        }
        else
        {
            app_key_push_event(APP_KEY_EVENT_RELEASE,
                                button->key_id,
                                button->key_mask,
                                0U);

            if ((button->combo_active == 0U) &&
                (button->long_reported == 0U) &&
                (app_key_elapsed(now_ms,
                                 button->press_start_ms,
                                 APP_KEY_CLICK_MIN_MS) != 0U))
            {
                if ((button->click_count == 1U) &&
                    (app_key_elapsed(now_ms,
                                     button->last_release_ms,
                                     APP_KEY_DOUBLE_GAP_MS) != 0U))
                {
                    app_key_push_event(APP_KEY_EVENT_DOUBLE_CLICK,
                                        button->key_id,
                                        button->key_mask,
                                        2U);
                    button->click_count = 0U;
                }
                else
                {
                    button->click_count = 1U;
                    button->last_release_ms = now_ms;
                }
            }
            else
            {
                button->click_count = 0U;
            }
        }
    }
}

static void app_key_update_long_press(uint32_t now_ms)
{
    uint8_t i;

    for (i = 0U; i < KEY_COUNT; i++)
    {
        APP_KEY_BUTTON_T *button = &s_app_key_buttons[i];

        if ((button->stable_pressed != 0U) &&
            (button->combo_active == 0U) &&
            (button->long_reported == 0U) &&
            (app_key_elapsed(now_ms,
                             button->press_start_ms,
                             APP_KEY_LONG_PRESS_MS) != 0U))
        {
            app_key_push_event(APP_KEY_EVENT_LONG_PRESS,
                                button->key_id,
                                button->key_mask,
                                0U);
            button->long_reported = 1U;
        }
    }
}

#endif /* APP_KEY_ENABLE_ADVANCED_EVENTS */

#if !APP_KEY_ENABLE_ADVANCED_EVENTS
static void app_key_update_simple_button(APP_KEY_BUTTON_T *button)
{
    uint8_t raw_pressed = key_is_pressed(button->key_id);

    if (raw_pressed != button->raw_pressed)
    {
        button->raw_pressed = raw_pressed;
        button->sample_count = 1U;
    }
    else if (button->sample_count < APP_KEY_DEBOUNCE_SAMPLES)
    {
        button->sample_count++;
    }

    if ((button->sample_count >= APP_KEY_DEBOUNCE_SAMPLES) &&
        (button->stable_pressed != raw_pressed))
    {
        button->stable_pressed = raw_pressed;
        app_key_push_event(raw_pressed != 0U ? APP_KEY_EVENT_PRESS : APP_KEY_EVENT_RELEASE,
                           button->key_id,
                           button->key_mask,
                           0U);
    }
}
#endif /* !APP_KEY_ENABLE_ADVANCED_EVENTS */

void APP_Key_Init(void)
{
    uint8_t i;

    s_app_key_event_head = 0U;
    s_app_key_event_tail = 0U;
    s_app_key_event_count = 0U;
#if APP_KEY_ENABLE_ADVANCED_EVENTS
    s_app_key_combo_mask = 0U;
#endif

    for (i = 0U; i < KEY_COUNT; i++)
    {
        APP_KEY_BUTTON_T *button = &s_app_key_buttons[i];

        button->key_id = (uint8_t)(i + 1U);
        button->key_mask = (uint8_t)(1U << i);
        button->raw_pressed = key_is_pressed(button->key_id);
        button->stable_pressed = button->raw_pressed;
        button->sample_count = 0U;
        button->click_count = 0U;
        button->long_reported = 0U;
        button->combo_active = 0U;
        button->raw_change_ms = 0U;
        button->press_start_ms = 0U;
        button->last_release_ms = 0U;
    }
}

void APP_Key_Task(void)
{
#if APP_KEY_ENABLE_ADVANCED_EVENTS
    uint8_t i;
    uint32_t now_ms = get_system_ms();

    app_key_flush_single_clicks(now_ms);

    for (i = 0U; i < KEY_COUNT; i++)
    {
        app_key_update_advanced_button(&s_app_key_buttons[i], now_ms);
    }

    app_key_update_combo();
    app_key_update_long_press(now_ms);
#else
    uint8_t i;

    for (i = 0U; i < KEY_COUNT; i++)
    {
        app_key_update_simple_button(&s_app_key_buttons[i]);
    }
#endif
}

uint8_t APP_Key_GetEvent(APP_KEY_EVENT_T *event)
{
    if ((event == 0) || (s_app_key_event_count == 0U))
    {
        return 0U;
    }

    *event = s_app_key_event_queue[s_app_key_event_tail];
    s_app_key_event_tail =
        (uint8_t)((s_app_key_event_tail + 1U) % APP_KEY_EVENT_QUEUE_SIZE);
    s_app_key_event_count--;

    return 1U;
}

void APP_Key_ClearEvents(void)
{
    s_app_key_event_head = 0U;
    s_app_key_event_tail = 0U;
    s_app_key_event_count = 0U;
}

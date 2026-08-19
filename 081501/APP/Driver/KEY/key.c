#include "key.h"

#define KEY_NUM                 5U  //PE7-PE11共5个普通按键
#define KEY_DEBOUNCE_TICKS      (KEY_DEBOUNCE_MS / KEY_SCAN_PERIOD_MS)
#define KEY_SHORT_PRESS_TICKS   (KEY_SHORT_PRESS_MS / KEY_SCAN_PERIOD_MS)
#define KEY_LONG_PRESS_TICKS    (KEY_LONG_PRESS_MS / KEY_SCAN_PERIOD_MS)
#define KEY_DOUBLE_GAP_TICKS    (KEY_DOUBLE_GAP_MS / KEY_SCAN_PERIOD_MS)

typedef struct
{
    uint8_t stable_pressed;     //消抖后确认的按键状态，1表示按下
    uint8_t debounce_count;     //当前电平连续变化的计数
    uint8_t long_reported;      //本次长按事件是否已经上报
    uint8_t second_press;       //当前按下是否为双击的第二次按下
    uint16_t press_ticks;       //本次持续按下的扫描次数
    uint16_t click_gap_ticks;   //第一次短按释放后的等待次数
    uint16_t pending_event;     //等待本次函数返回的按键事件
} Key_State_t;

volatile uint16_t Key_Value = 0U;  //锁存最近一次非零按键事件，业务处理后清零
volatile uint8_t Key6_Exti_Flag = 0;

static Key_State_t key_state[KEY_NUM];

static const uint32_t key_pin[KEY_NUM] =
{
    GPIO_PIN_7,
    GPIO_PIN_8,
    GPIO_PIN_9,
    GPIO_PIN_10,
    GPIO_PIN_11,
};

//初始化PE7-PE11五个普通按键，按键按下时接地
void Key_Init(void)
{
    rcu_periph_clock_enable(RCU_GPIOE);
    gpio_mode_set(GPIOE, GPIO_MODE_INPUT, GPIO_PUPD_PULLUP,
                  GPIO_PIN_7 | GPIO_PIN_8 | GPIO_PIN_9 |
                  GPIO_PIN_10 | GPIO_PIN_11);
}

//检测五个普通按键并返回短按、普通按下、长按或双击事件
uint16_t Key_Detect(void)
{
    uint8_t i;
    uint16_t event = 0U;

    for (i = 0U; i < KEY_NUM; i++)
    {
        uint8_t raw_pressed;
        uint8_t state_changed = 0U;
        uint16_t key_number = (uint16_t)i + 1U;

        raw_pressed = (gpio_input_bit_get(GPIOE, key_pin[i]) == RESET) ? 1U : 0U;

        if (raw_pressed != key_state[i].stable_pressed)
        {
            if (key_state[i].debounce_count < KEY_DEBOUNCE_TICKS)
            {
                key_state[i].debounce_count++;
            }

            if (key_state[i].debounce_count >= KEY_DEBOUNCE_TICKS)
            {
                key_state[i].stable_pressed = raw_pressed;
                key_state[i].debounce_count = 0U;
                state_changed = 1U;
            }
        }
        else
        {
            key_state[i].debounce_count = 0U;
        }

        if ((state_changed != 0U) && (key_state[i].stable_pressed != 0U))
        {
            key_state[i].press_ticks = 0U;
            key_state[i].long_reported = 0U;
            key_state[i].second_press =
                (key_state[i].click_gap_ticks > 0U &&
                 key_state[i].click_gap_ticks <= KEY_DOUBLE_GAP_TICKS) ? 1U : 0U;
        }

        if (key_state[i].stable_pressed != 0U)
        {
            if (key_state[i].press_ticks < UINT16_MAX)
            {
                key_state[i].press_ticks++;
            }

            if ((key_state[i].second_press != 0U) &&
                (key_state[i].press_ticks > KEY_SHORT_PRESS_TICKS))
            {
                key_state[i].pending_event = key_number;
                key_state[i].click_gap_ticks = 0U;
                key_state[i].second_press = 0U;
            }

            if ((key_state[i].long_reported == 0U) &&
                (key_state[i].press_ticks >= KEY_LONG_PRESS_TICKS))
            {
                key_state[i].pending_event = (uint16_t)(key_number * 111U);
                key_state[i].long_reported = 1U;
                key_state[i].click_gap_ticks = 0U;
                key_state[i].second_press = 0U;
            }
        }

        if ((state_changed != 0U) && (key_state[i].stable_pressed == 0U))
        {
            if (key_state[i].long_reported != 0U)
            {
                key_state[i].long_reported = 0U;
            }
            else if (key_state[i].press_ticks <= KEY_SHORT_PRESS_TICKS)
            {
                if (key_state[i].second_press != 0U)
                {
                    key_state[i].pending_event = (uint16_t)(key_number * 1111U);
                    key_state[i].click_gap_ticks = 0U;
                    key_state[i].second_press = 0U;
                }
                else
                {
                    key_state[i].click_gap_ticks = 1U;
                }
            }
            else
            {
                key_state[i].pending_event = (uint16_t)(key_number * 11U);
                key_state[i].click_gap_ticks = 0U;
                key_state[i].second_press = 0U;
            }

            key_state[i].press_ticks = 0U;
        }

        if ((key_state[i].click_gap_ticks > 0U) &&
            (key_state[i].second_press == 0U) &&
            !((state_changed != 0U) && (key_state[i].stable_pressed == 0U)))
        {
            key_state[i].click_gap_ticks++;

            if (key_state[i].click_gap_ticks > KEY_DOUBLE_GAP_TICKS)
            {
                key_state[i].pending_event = key_number;
                key_state[i].click_gap_ticks = 0U;
            }
        }

        if ((event == 0U) && (key_state[i].pending_event != 0U))
        {
            event = key_state[i].pending_event;
            key_state[i].pending_event = 0U;
        }
    }

    return event;
}
//按键6用于唤醒
void Key6_ExtiInit(void)
{
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_SYSCFG);

    gpio_mode_set(GPIOA, GPIO_MODE_INPUT, GPIO_PUPD_PULLUP, GPIO_PIN_0);

    syscfg_exti_line_config(EXTI_SOURCE_GPIOA, EXTI_SOURCE_PIN0);

    exti_init(EXTI_0, EXTI_INTERRUPT, EXTI_TRIG_FALLING);
    exti_interrupt_flag_clear(EXTI_0);

    nvic_irq_enable(EXTI0_IRQn, 1, 0);
}

void Key_Stat(void)
{
    uint16_t event = Key_Detect();

    if ((event != 0U) && (Key_Value == 0U))
    {
        Key_Value = event;
    }
}

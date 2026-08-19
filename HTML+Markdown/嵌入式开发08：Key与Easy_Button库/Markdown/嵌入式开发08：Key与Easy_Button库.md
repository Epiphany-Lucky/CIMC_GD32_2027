# 嵌入式开发08：KEY 与 Easy_Button 思路

## 本课说明

原始 `081501` 工程中的普通按键引脚定义为：`KEY1=PE7`、`KEY2=PE8`、`KEY3=PE9`、`KEY4=PE10`、`KEY5=PE11`。当前 `APP_V1` 工程已经恢复为这组五键映射，下面的内容全部以当前工程代码为准。

本工程不引入 `ebtn` 库，而是使用结构体和自己的状态机完成同类功能：硬件层负责 GPIO 初始化和原始电平读取，APP 层负责软件消抖、按下/释放、单击、双击、长按和组合键。

## 0. 当前工程的分层和调用链

```text
HardWare/KEY/KEY.h       按键引脚宏、按键编号、硬件接口
HardWare/KEY/KEY.c       Key_Init()、key_is_pressed()、key_read_raw()
Function/APP_KEY.h       状态结构体、事件枚举、参数宏、APP 接口
Function/APP_KEY.c       消抖、长按、双击、组合键和事件队列
Function/Function.c      10 ms 调度 APP_Key_Task()
```

```text
System_Init()
  ├─ systick_config()       建立 1 ms 系统时基
  ├─ Key_Init()              配置 PE7/PE8/PE9/PE10/PE11
  └─ APP_Key_Init()          初始化每个按键的结构体

UsrFunction()
  └─ APP_Key_Task()         每 10 ms 扫描并更新状态
       ├─ key_is_pressed()
       ├─ 软件消抖
       ├─ 事件识别
       └─ APP_Key_GetEvent() 供业务层读取事件
```

## 1. 原始课件对应的按键引脚

| 按键 | GPIO 端口 | 按下电平 | 逻辑编号 | 掩码 |
| --- | --- | --- | --- | --- |
| KEY1 | PE7 | 低电平 | `KEY1_ID=1U` | `1U << 0` |
| KEY2 | PE8 | 低电平 | `KEY2_ID=2U` | `1U << 1` |
| KEY3 | PE9 | 低电平 | `KEY3_ID=3U` | `1U << 2` |
| KEY4 | PE10 | 低电平 | `KEY4_ID=4U` | `1U << 3` |
| KEY5 | PE11 | 低电平 | `KEY5_ID=5U` | `1U << 4` |

这是 `081501/APP/Driver/KEY/key.c` 中的原始普通按键对应关系。按键电路使用 GPIOE 内部上拉：松开时为高电平，按下接地后为低电平。原工程中的 PA0 `Key6_ExtiInit()` 是独立唤醒输入，本课的普通 APP_KEY 五键模型不包含它。

## 2. 硬件接口层：KEY.h

```c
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

void Key_Init(void);
uint8_t key_read_raw(void);
uint8_t key_is_pressed(uint8_t key_id);

#endif
```

五个普通按键全部位于 GPIOE，因此可以一次性配置 PE7～PE11。PA0 仍保留给原工程的 Key6 唤醒 EXTI，不放入本次普通按键事件数组。

## 3. 底层初始化：Key_Init()

初始化顺序是：打开 GPIOA/GPIOB 时钟，再把四个引脚配置成带内部上拉的输入。

```c
#include "KEY.h"

void Key_Init(void)
{
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_GPIOB);

    /* PE7～PE11：KEY1～KEY5，输入上拉 */
    gpio_mode_set(KEY_GPIO_PORT,
                  GPIO_MODE_INPUT,
                  GPIO_PUPD_PULLUP,
                  KEY_GPIO_PINS);
}
```

`GPIO_MODE_INPUT` 表示由外部电路输入，`GPIO_PUPD_PULLUP` 使松开状态稳定为高电平。按下接地后读取为 `RESET`，所以当前项目是低电平有效。

## 4. 原始采样：key_is_pressed()

硬件层把物理电平统一转换为逻辑语义：返回 1 表示按下，返回 0 表示松开。

```c
uint8_t key_is_pressed(uint8_t key_id)
{
    switch (key_id)
    {
    case KEY1_ID:
        return (uint8_t)(gpio_input_bit_get(KEY1_GPIO_PORT,
                                             KEY1_GPIO_PIN) == RESET);
    case KEY2_ID:
        return (uint8_t)(gpio_input_bit_get(KEY2_GPIO_PORT,
                                             KEY2_GPIO_PIN) == RESET);
    case KEY3_ID:
        return (uint8_t)(gpio_input_bit_get(KEY3_GPIO_PORT,
                                             KEY3_GPIO_PIN) == RESET);
    case KEY4_ID:
        return (uint8_t)(gpio_input_bit_get(KEY4_GPIO_PORT,
                                             KEY4_GPIO_PIN) == RESET);
    case KEY5_ID:
        return (uint8_t)(gpio_input_bit_get(KEY5_GPIO_PORT,
                                             KEY5_GPIO_PIN) == RESET);
    default:
        return 0U;
    }
}
```

`key_read_raw()` 保留原始课件的返回值约定：0 表示无键，1～5 表示按键编号。多个键同时按下时，KEY5 具有最高返回优先级；因此组合键必须分别读取五个 `key_is_pressed()`，不能依赖单值的 `key_read_raw()`。

原始课件中的四行读取本身没有消抖；本工程把消抖放到 APP 层，硬件层保持单一职责。

## 5. APP 参数和事件类型

```c
/* 1：消抖 + 长按 + 双击 + 组合键；0：只做连续采样消抖 */
#define APP_KEY_ENABLE_ADVANCED_EVENTS 1U

#define APP_KEY_DEBOUNCE_SAMPLES 3U
#define APP_KEY_DEBOUNCE_MS       20U
#define APP_KEY_CLICK_MIN_MS      50U
#define APP_KEY_DOUBLE_GAP_MS     300U
#define APP_KEY_LONG_PRESS_MS     500U
#define APP_KEY_EVENT_QUEUE_SIZE  8U
```

默认值为 1，启用高级事件。改成 `0U` 后，只连续采样 3 次，不使用 `get_system_ms()`，不识别长按、双击和组合键。

```c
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
    APP_KEY_EVENT_TYPE_T type;
    uint8_t key_id;
    uint8_t key_mask;
    uint8_t click_count;
} APP_KEY_EVENT_T;
```

## 6. 用结构体保存每个按键的状态

```c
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
```

字段作用：`raw_pressed` 是最近一次 GPIO 采样，`stable_pressed` 是消抖确认结果；`raw_change_ms`、`press_start_ms` 和 `last_release_ms` 用于时间事件；`click_count` 用于单击/双击窗口；`long_reported` 防止长按重复上报；`combo_active` 表示该键当前被组合键接管。

## 7. APP_Key_Init()：初始化结构体内容

APP 初始化在 `Key_Init()` 之后执行。把当前电平同时作为原始状态和稳定状态，可以避免上电时凭空产生边沿事件。

```c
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
```

初始化后的映射为：`s_app_key_buttons[0]` 对应 PE7/KEY1/mask 00001B，`[1]` 对应 PE8/KEY2/mask 00010B，`[2]` 对应 PE9/KEY3/mask 00100B，`[3]` 对应 PE10/KEY4/mask 01000B，`[4]` 对应 PE11/KEY5/mask 10000B。

## 8. 高级模式的处理流程

调度器每 10 ms 调用 `APP_Key_Task()`。原始状态改变时记录 `raw_change_ms`，只有新状态持续 `APP_KEY_DEBOUNCE_MS=20 ms`，才更新 `stable_pressed` 并生成 PRESS/RELEASE：

```text
GPIO 原始电平改变
        ↓
记录 raw_change_ms
        ↓ 持续 20 ms
更新 stable_pressed
        ↓
PRESS 或 RELEASE
```

稳定按下时记录 `press_start_ms`。持续达到 500 ms 且尚未报告时产生一次 LONG_PRESS，并锁存 `long_reported`。

第一次短按释放后保存 `click_count=1` 和 `last_release_ms`。300 ms 内再次完成短按就产生 DOUBLE_CLICK；窗口超时才补发 CLICK，所以单击事件会延迟结算。

稳定按下的按键数量达到 2 个时，产生一个 COMBO 事件：`key_id=0`，`key_mask` 保存参与者，同时将参与者的 `combo_active` 置 1，抑制这次动作的单键点击和长按。所有成员释放后清除组合状态。

## 9. 简单模式：只使用连续采样消抖

当 `APP_KEY_ENABLE_ADVANCED_EVENTS` 为 `0U` 时，不计时，只要求连续 3 次采样一致：

```c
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
        app_key_push_event(raw_pressed != 0U ? APP_KEY_EVENT_PRESS
                                             : APP_KEY_EVENT_RELEASE,
                           button->key_id,
                           button->key_mask,
                           0U);
    }
}
```

这与原始课件的四行“无消抖读取”不同：原始读取方式保留不变，但本工程在 APP 层增加了连续采样确认，适合只需要可靠按下/释放的应用。

## 10. 调度器和应用层读取

初始化顺序必须是 `systick_config()`、`Key_Init()`、`APP_Key_Init()`；调度表每 10 ms 执行按键 APP：

```c
static TASK_T Scheduler_Task[] =
{
    {APP_Key_Task, 10U, 0U},
    {APP_LED_Task, 500U, 0U}
};

void System_Init(void)
{
    systick_config();
    LED_Init();
    Key_Init();
    APP_Key_Init();
    task_num = sizeof(Scheduler_Task) / sizeof(TASK_T);
}
```

业务 APP 通过事件队列读取，而不是直接改动状态机：

```c
APP_KEY_EVENT_T event;

while (APP_Key_GetEvent(&event) != 0U)
{
    if ((event.type == APP_KEY_EVENT_CLICK) &&
        (event.key_id == KEY1_ID))
    {
        /* 例如：切换 LED1 */
    }
    else if (event.type == APP_KEY_EVENT_DOUBLE_CLICK)
    {
        /* 例如：切换工作模式 */
    }
    else if (event.type == APP_KEY_EVENT_COMBO)
    {
        /* 通过 event.key_mask 判断组合成员 */
    }
}
```

## 11. 与 Easy_Button/ebtn 课件的关系

原始课件用 `ebtn` 说明按键实例、时间参数、回调和组合键。当前工程不依赖它，而是把这些概念展开：

| 原始课件思想 | 当前工程实现 |
| --- | --- |
| 按键实例 | `APP_KEY_BUTTON_T` |
| 时间参数 | `APP_KEY_DEBOUNCE_MS` 等宏 |
| 事件通知 | `APP_KEY_EVENT_T` 事件队列 |
| 组合键 | `key_mask` 与 `combo_active` |
| 周期处理 | `APP_Key_Task()` |

这样可以直接看到初始化字段、状态变化和事件生成过程，同时符合本项目“硬件层 + APP 层”的文件组织方式。

## 12. 调试顺序与验收

1. 检查 GPIOE 时钟和 PE7/PE8/PE9/PE10/PE11 的输入上拉配置。
2. 确认松开为高电平、按下为低电平。
3. 单独验证 `key_is_pressed(KEY1_ID)` 到 `KEY5_ID` 的逻辑结果。
4. 确认 `APP_Key_Init()` 写入正确的 `key_id`、`key_mask` 和初始状态。
5. 高级模式验证 20 ms 消抖、单击、300 ms 双击窗口、500 ms 长按和组合键。
6. 简单模式验证只产生 PRESS/RELEASE，不产生长按、双击和组合键。

## 实验验收

- 能写出 PE7/PE8/PE9/PE10/PE11 的输入上拉初始化。
- 能说明 `raw_pressed` 和 `stable_pressed` 的区别。
- 能解释 `APP_KEY_BUTTON_T` 中每个状态和计时字段的用途。
- 能用 `APP_Key_GetEvent()` 消费事件，不直接修改状态机内部变量。
- 能说明当前工程不使用 `ebtn`，但保留了 Easy_Button 的事件化设计思想。

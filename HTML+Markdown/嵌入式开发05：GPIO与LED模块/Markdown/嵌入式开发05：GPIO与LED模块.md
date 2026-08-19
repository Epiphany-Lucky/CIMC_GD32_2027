# 嵌入式开发05：GPIO 与 LED 模块

## 本课目标

- 从 GPIOD 时钟、GPIO 模式和输出初值开始，完成 LED 硬件初始化。
- 理解 `LED.h` 中的端口宏、引脚宏和 `ucLed[]` 逻辑状态数组。
- 理解 `LED.c` 如何把逻辑状态映射到 PD10～PD15。
- 按项目约定把硬件层和 `Function/APP_LED.c` 应用层分开。
- 通过 500 ms 调度任务实现不阻塞主循环的 LED 心跳。

## 0. 当前工程的分层关系

本项目的 LED 代码不把“GPIO 初始化”和“业务闪烁”混在一个文件里，而是分成两层：

```text
HardWare/LED/LED.h       硬件接口、端口和引脚定义
HardWare/LED/LED.c       LED_Init()、led_disp()、ucLed[]
Function/APP_LED.h       LED 应用任务接口
Function/APP_LED.c       APP_LED_Task()，只描述用户运行行为
Function/Function.c      系统初始化和任务调度注册
```

完整调用链如下：

```text
main()
  └─ System_Init()
       ├─ systick_config()       建立 1 ms 系统时基
       └─ LED_Init()              初始化 GPIOD 和 PD10～PD15

main() 循环
  └─ UsrFunction()
       └─ APP_LED_Task()         每 500 ms 被调度一次
            ├─ 修改 ucLed[0]
            └─ led_disp(ucLed)
                 └─ GPIO 输出到 PD10～PD15
```

硬件层只提供“怎样控制 LED”的能力；APP 层决定“什么时候、为什么改变 LED”。

## 1. 先确认板级连接和有效电平

当前工程使用 GPIOD 的 6 个引脚：

| 逻辑 LED | GPIO 引脚 | 逻辑数组下标 |
| --- | --- | --- |
| LED1 | PD10 | `ucLed[0]` |
| LED2 | PD11 | `ucLed[1]` |
| LED3 | PD12 | `ucLed[2]` |
| LED4 | PD13 | `ucLed[3]` |
| LED5 | PD14 | `ucLed[4]` |
| LED6 | PD15 | `ucLed[5]` |

当前驱动用 `SET` 或 `RESET` 直接写 GPIO。`ucLed[]` 的 0/1 是逻辑状态，是否代表亮或灭最终取决于开发板 LED 的接法。`LED_Init()` 先把所有引脚写为 `RESET`，作为确定的上电初值；如果实物板是低电平点亮，则需要根据原理图调整应用逻辑或驱动映射。

## 2. 硬件接口层：先写 LED.h

头文件保存端口、引脚和公开函数。宏集中管理硬件资源，应用层不需要重复写 `GPIO_PIN_10` 到 `GPIO_PIN_15`。

```c
#ifndef __LED_H
#define __LED_H

#include "HeaderFiles.h"

#define LED_COUNT     6U
#define LED_GPIO_PORT GPIOD
#define LED_GPIO_PINS (GPIO_PIN_10 | GPIO_PIN_11 | GPIO_PIN_12 | \
                       GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15)

extern uint8_t ucLed[LED_COUNT];

void LED_Init(void);
void led_disp(uint8_t *led_state);

#endif
```

这里有三个边界：

1. `LED_GPIO_PORT` 和 `LED_GPIO_PINS` 描述硬件资源。
2. `ucLed[]` 是由硬件驱动维护、供应用使用的逻辑状态。
3. `LED_Init()` 和 `led_disp()` 是硬件层公开给上层的接口。

## 3. 底层初始化：LED_Init()

初始化必须按“时钟 → 模式 → 输出类型和速度 → 安全初值”的顺序完成。

```c
#include "LED.h"

uint8_t ucLed[LED_COUNT] = {0U, 0U, 0U, 0U, 0U, 0U};

void LED_Init(void)
{
    /* 1. 开启 GPIOD 外设时钟 */
    rcu_periph_clock_enable(RCU_GPIOD);

    /* 2. PD10～PD15 配置为普通输出，关闭上下拉 */
    gpio_mode_set(LED_GPIO_PORT,
                  GPIO_MODE_OUTPUT,
                  GPIO_PUPD_NONE,
                  LED_GPIO_PINS);

    /* 3. 配置推挽输出和输出速度 */
    gpio_output_options_set(LED_GPIO_PORT,
                            GPIO_OTYPE_PP,
                            GPIO_OSPEED_50MHZ,
                            LED_GPIO_PINS);

    /* 4. 设置确定的上电初值：所有 LED 关闭 */
    gpio_bit_reset(LED_GPIO_PORT, LED_GPIO_PINS);
}
```

### 每个初始化参数的职责

- `rcu_periph_clock_enable(RCU_GPIOD)`：给 GPIOD 提供工作时钟。没有时钟，后续 GPIO 配置不能可靠生效。
- `GPIO_MODE_OUTPUT`：选择普通 GPIO 输出模式。
- `GPIO_PUPD_NONE`：输出场景关闭内部上下拉。
- `GPIO_OTYPE_PP`：配置推挽输出，GPIO 可以主动拉高或拉低。
- `GPIO_OSPEED_50MHZ`：选择输出速度等级。它不是 LED 的闪烁频率，闪烁周期由 APP 调度器决定。
- `gpio_bit_reset()`：在初始化结束时给出确定电平，避免 LED 上电状态不可预测。

## 4. 硬件输出接口：led_disp()

`led_disp()` 是“逻辑状态到物理引脚”的唯一映射位置。应用层只需要修改 `ucLed[]`，不直接操作 GPIO。

```c
void led_disp(uint8_t *led_state)
{
    if (led_state == 0)
    {
        return;
    }

    gpio_bit_write(LED_GPIO_PORT, GPIO_PIN_10,
                   led_state[0] ? SET : RESET);
    gpio_bit_write(LED_GPIO_PORT, GPIO_PIN_11,
                   led_state[1] ? SET : RESET);
    gpio_bit_write(LED_GPIO_PORT, GPIO_PIN_12,
                   led_state[2] ? SET : RESET);
    gpio_bit_write(LED_GPIO_PORT, GPIO_PIN_13,
                   led_state[3] ? SET : RESET);
    gpio_bit_write(LED_GPIO_PORT, GPIO_PIN_14,
                   led_state[4] ? SET : RESET);
    gpio_bit_write(LED_GPIO_PORT, GPIO_PIN_15,
                   led_state[5] ? SET : RESET);
}
```

调用关系可以写成：

```text
ucLed[0] = 1
    ↓
led_disp(ucLed)
    ↓
GPIO_PIN_10 输出 SET
    ↓
PD10 → 限流电阻 → LED1 → 形成电流回路
```

如果六盏灯的硬件连接顺序发生变化，只修改 `led_disp()` 的映射，不需要修改所有 APP 代码。

## 5. 应用接口层：APP_LED.h

应用层不重新声明底层 GPIO，只包含 LED 硬件接口并公开一个任务函数。

```c
#ifndef __APP_LED_H
#define __APP_LED_H

#include "LED.h"

void APP_LED_Task(void);

#endif
```

## 6. 应用运行层：APP_LED.c

当前工程的 APP 任务每次被调度时翻转 LED1。它只修改逻辑状态并调用显示接口，不包含 `rcu_periph_clock_enable()`、`gpio_mode_set()` 等初始化代码。

```c
#include "APP_LED.h"

void APP_LED_Task(void)
{
    static uint8_t phase = 0U;

    phase = (uint8_t)!phase;
    ucLed[0] = phase;
    led_disp(ucLed);
}
```

这段代码的职责只有两件事：

1. `phase` 保存应用层闪烁状态。
2. `led_disp()` 把应用状态提交给硬件。

驱动层不使用 `delay_1ms()`，因此 LED 任务不会阻塞按键扫描或其他任务。

## 7. 系统初始化与调度注册

`Function.c` 负责初始化顺序和调度表。当前实现中按键任务每 10 ms 扫描一次，LED 任务每 500 ms 运行一次。

```c
typedef struct
{
    void (*task_func)(void);
    uint32_t rate_ms;
    uint32_t last_run;
} TASK_T;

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

运行入口保持简单：

```c
int main(void)
{
    System_Init();

    while (1)
    {
        UsrFunction();
    }
}
```

调度器用 `get_system_ms()` 判断任务是否到期。LED 闪烁的 500 ms 是任务周期，不是 GPIO 输出速度；SysTick 提供的是 1 ms 内部时基。

## 8. 调试顺序

建议从底层向上逐级验证：

1. 检查 `LED_Init()` 是否被 `System_Init()` 调用。
2. 检查工程是否加入 `HardWare/LED/LED.c` 和 `Function/APP_LED.c`。
3. 临时调用 `led_disp(ucLed)`，确认 PD10～PD15 是否能输出。
4. 确认 `ucLed[0]` 的逻辑变化，再确认 `APP_LED_Task()` 是否按 500 ms 执行。
5. 如果灯逻辑相反，检查原理图的高低电平有效关系。
6. 如果系统卡顿，检查是否在 LED 驱动或 APP 中加入了阻塞延时。

## 实验验收

- 能解释 `RCU_GPIOD`、`GPIO_MODE_OUTPUT`、`GPIO_OTYPE_PP` 和 `GPIO_OSPEED_50MHZ` 的作用。
- 能独立写出 `LED_Init()` 和 `led_disp()`。
- 能说明 `ucLed[0]` 为什么不会自动改变 PD10，必须调用 `led_disp()`。
- 下载程序后，LED1 按 500 ms 周期变化，同时按键扫描任务仍能继续运行。

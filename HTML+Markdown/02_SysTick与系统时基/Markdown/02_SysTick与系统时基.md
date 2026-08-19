# 第 02 课：SysTick 与系统时基

## 学习目标

- 解释系统时基在嵌入式程序中的作用。
- 理解 SysTick 如何产生 1 ms 节拍。
- 说明为什么中断只维护时间，不直接处理复杂业务。
- 能把阻塞式等待改写成基于时间戳的非阻塞逻辑。

## 从零理解：系统时基就是全系统共用的一把时间尺

单片机不会天然知道“过了 10 ms”，它只能根据内核时钟不断计数。SysTick 的作用，是把高速、连续的时钟计数整理成所有任务都能理解的节拍：每发生一次 1 ms 中断，系统时间就向前走一格。按键、LED、UART 超时、OLED 刷新和 Flash 任务都可以使用同一把尺子。

可以把它想成学校的统一铃声。如果每个学生都自己估算一节课什么时候结束，课堂会互相错乱；学校设置统一铃声后，所有人都以同一个时间点开始和结束。SysTick 中断像铃声，只负责报时和更新计数；具体任务像学生，听到时间后在主循环中决定自己是否该做事。

### 1 ms 节拍从哪里来

`SystemCoreClock` 表示 Cortex-M 内核工作的频率，`SysTick_Config(SystemCoreClock / 1000U)` 把高速时钟分成每 1 ms 触发一次。计数到期后进入 `SysTick_Handler()`，执行极短的时间维护代码，更新 `delay`、`sys_ms` 等变量；普通任务通过 `get_system_ms()` 读取时间，再用“当前时间减上次运行时间”判断自己是否到期。

中断不能直接刷新整块 OLED、等待 UART、擦除 Flash 或解析复杂协议。若一次中断占用超过 1 ms，下一次节拍会被延迟，整个系统都会变慢。合理的边界是：中断负责计数和设置标志，`UsrFunction()` 负责在主循环中推进业务。

`sys_ms` 和 `delay` 可能在中断中改变，也会在普通函数中读取。`volatile` 告诉编译器这些内存可能被异步修改，不能擅自缓存。但它不自动解决多字节读写原子性、竞态或逻辑同步问题。

系统计数器最终会回绕到 0。直接判断 `now > target` 在回绕附近容易出错；常用的无符号差值 `(uint32_t)(now - last_run) >= interval` 利用了整数的模运算，在周期远小于计数器范围时仍可判断经过的时间。

## 一、为什么需要统一时间

假设按键每 10 ms 检查一次，采样每 5 ms 处理一次，状态上报每 1000 ms 执行一次。如果每个功能都用自己的空循环估算时间，会产生三个问题：

1. 编译优化或主频变化后，空循环时间会变化。
2. 一个功能等待时，其他功能可能无法及时运行。
3. 很难回答“这个任务究竟多久运行一次”。

因此需要一个全系统共享的时间变量。当前工程参考代码位于：

```text
APP_V1/User/systick.c
APP_V1/User/gd32f4xx_it.c
```

## 二、1 ms 时基的组成

```text
内核时钟 → SysTick 重装载值 → 每 1 ms 产生中断 → 时间变量累加 → 任务比较周期
```

如果 `SystemCoreClock` 表示每秒的内核时钟次数，那么：

```text
每秒中断次数 = SystemCoreClock / 重装载值
```

配置目标是每秒 1000 次，因此常见的教学表达是：

```c
SysTick_Config(SystemCoreClock / 1000U);
```

这只是时基原理示例。实际工程还要确认系统时钟已经初始化、SysTick 配置没有超出硬件范围，并且中断向量能够指向正确的处理函数。

## 三、当前工程实现

下面的代码对应当前 `APP_V1/User/systick.c` 的实现。SysTick 每 1 ms 进入一次中断，`gd32f4xx_it.c` 中的 `SysTick_Handler()` 调用 `delay_decrement()`，由该函数同时维护阻塞延时和系统毫秒计数：

```c
volatile static uint32_t delay = 0U;
volatile static uint32_t sys_ms = 0U;

void systick_config(void)
{
    const uint32_t tick_hz = 1000U;

    if (SysTick_Config(SystemCoreClock / tick_hz))
    {
        while (1) { }
    }
    NVIC_SetPriority(SysTick_IRQn, 0x00U);
}

void SysTick_Handler(void)
{
    delay_decrement();
}

void delay_decrement(void)
{
    sys_ms++;

    if (delay != 0U)
    {
        delay--;
    }
}

uint32_t get_system_ms(void)
{
    return sys_ms;
}
```

`get_system_ms()` 返回自 SysTick 启动以来经过的毫秒数。计数器是 `uint32_t`，运行约 49.7 天后会回绕到 0；周期任务应使用无符号差值判断间隔，不要直接比较绝对时间大小。

### 逐段解释

#### `volatile` 的作用

`sys_ms` 由中断更新，普通代码读取。编译器如果认为它“不会自己改变”，可能会把读取结果缓存起来；`volatile` 用来告诉编译器：这个变量可能被硬件或中断随时改变，每次使用都要重新读取。

#### 为什么维护两个变量

- `sys_ms` 是由 SysTick 中断维护的系统毫秒时间，用来给任务做时间戳比较。
- `delay` 是一个简单的倒计时，可支持初始化阶段或低风险场景中的短等待。

这两个变量的用途不同，不应混为一个变量。

#### 中断中为什么不刷新 OLED

OLED 刷新、文件写入、复杂协议解析都可能执行较长时间。把它们放进 SysTick 中断，会增加中断占用时间，影响系统中其他中断和主循环响应。

## 四、阻塞式等待与时间戳判断

### 阻塞式写法

```c
void show_once(void)
{
    output_start_message();
    delay_1ms(1000U);
    output_end_message();
}
```

这段代码的含义是“先输出，再等待 1 秒，再输出”。如果等待函数内部一直循环，当前执行流就被占住了。

### 时间戳写法

```c
static uint32_t last_report_ms = 0U;

void report_periodically(void)
{
    const uint32_t interval_ms = 1000U;
    const uint32_t now_ms = get_system_ms();

    if ((uint32_t)(now_ms - last_report_ms) >= interval_ms)
    {
        last_report_ms = now_ms;
        send_report_once();
    }
}
```

这段代码每次被调用时都很快返回：时间没到就跳过，时间到了才执行一次。它是后续裸机调度器的基础。

## 五、无符号差值为什么常用

系统时间通常使用 `uint32_t`，它达到最大值后会回到 0。若使用：

```c
if (now_ms >= last_run + interval_ms)
```

在加法溢出附近需要额外小心；使用：

```c
if ((uint32_t)(now_ms - last_run) >= interval_ms)
```

在周期远小于计数器总范围的前提下，通常更容易正确处理回绕。课堂中要强调：这不是“任何超长周期都安全”，而是适用于常规短周期任务的工程写法。

## 六、本课练习

1. 画出“内核时钟 → SysTick → `delay_decrement()` → `sys_ms` → 任务判断”的链路。
2. 将“启动后阻塞等待 2 秒”的代码改成状态变量加时间戳。
3. 解释 `volatile` 为什么不能简单理解成“速度更快”。
4. 说明为什么 TF 卡写入不应该直接放在 SysTick 中断中。

## 七、验收标准

学员可以用自己的话回答：

- SysTick 做了什么？
- `sys_ms` 谁来更新？`get_system_ms()` 谁来读取？
- 阻塞等待为什么会影响其他任务？
- 时间戳任务为什么必须保存“上次运行时间”？

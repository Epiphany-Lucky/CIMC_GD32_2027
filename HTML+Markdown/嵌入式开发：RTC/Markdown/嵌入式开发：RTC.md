# 嵌入式开发：RTC 实时时钟与时间管理

## 课程定位

本课是 SPI Flash 之后的第一课系统工程扩展，依据以下工程内容重新组织：

- `081501/APP/Driver/RTC/RTC.c`
- `081501/APP/Driver/RTC/RTC.h`
- `081501/APP/Function/APP_Task.c`
- `081501/APP/Function/APP_Ascll.c`
- `081501/APP/Function/APP_TF.c`

课程保留 `RTC_Init()`、`rtc_pre_config()`、`rtc_setup()`、`rtc_set_time()`、`rtc_get_time()`、`rtc_show_time()`、`bw_get_time()` 和 `bw_set_time()` 等工程定义名称，但代码按照“底层原理—驱动封装—应用层调用”重新编写，不直接复制原工程文件。

## 学习目标

完成本课后，应当能够：

1. 解释 RTC、SysTick 和 Unix 时间戳的区别。
2. 说明 LXTAL、异步预分频器、同步预分频器和 1 Hz 计时之间的关系。
3. 理解 `RTC_BKP0` 为什么可以用来判断是否首次初始化。
4. 使用 `rtc_set_time()`、`rtc_get_time()` 和 `rtc_show_time()` 完成时间设置、读取和输出。
5. 解释 BCD 与十进制的区别，并知道转换应该放在哪一层。
6. 使用 `bw_get_time()`、`bw_set_time()` 在日期时间和 Unix 时间戳之间转换。
7. 将 RTC 接入 `my_printf()`、`RS485_Printf()`、OLED、报警记录、SPI Flash 和 SD 文件命名。
8. 能够针对时间不走、复位丢时间、BCD 错误、闰年错误和日志时间异常进行排查。

## 从零理解：RTC 是设备的“不会忘记时间的钟表”

如果刚接触单片机，可以先把 RTC 想成设备内部的一只独立钟表。CPU 像办公室里的工作人员，工作时可以用 SysTick 计算毫秒；RTC 则像墙上的挂钟，即使工作人员暂时休息、主循环没有一直运行，它仍然按照自己的低速时钟继续走。CPU 需要知道现在几点时，只是去读取挂钟的当前刻度。

可以这样对应：32.768 kHz 晶振像钟表内部稳定摆动的摆轮；预分频器像齿轮组，把很快的摆动逐级降下来；RTC 秒计数器像秒针；日期寄存器像日历；备份寄存器像“已经校准过”的标签。标签存在时，普通复位不会再次把时间改回默认值；标签不存在时，系统才认为这是第一次初始化。

### RTC 与 SysTick 不是同一类时间

| 时间来源 | 适合解决的问题 | 典型特点 |
|---|---|---|
| SysTick | 1 ms 任务调度、超时和软件延时 | 通常由系统主时钟驱动，复位后计数重新开始 |
| RTC | 年月日时分秒、定时唤醒和掉电保持 | 由低速时钟驱动，属于备份域时间 |
| Unix 时间戳 | 比较先后、计算间隔和保存日志 | 把日期时间变成连续的秒数 |

底层 RTC 读出来的字段只是硬件保存的年月日时分秒。应用层还要决定如何显示、如何传输、如何保存，以及如何判断两个时间谁更早。例如 OLED 需要字符串格式，RS485 需要协议约定的字节序，报警记录需要稳定的时间戳，文件名可能需要 `20260818_143000.TXT` 这样的格式。相同的底层时间，在不同应用中会被转换成不同的表达形式。

一个重要误区是：RTC 初始化函数不能每次复位都设置默认时间。如果每次复位都执行默认设置，设备会在看门狗复位、软件复位或下载程序后回到旧时间，所有日志先后关系都会失真。本工程使用 `RTC_BKP0` 保存初始化标志，把“第一次配置”和“后续恢复运行”分开。

## 1. 从 LXTAL 到 1 秒节拍

学习 RTC 时，不要从 API 名称开始背。先追踪频率经过了什么：外部低速晶振提供原始节拍，异步预分频器和同步预分频器共同把频率降到 1 Hz，RTC 的日历逻辑再用每个 1 Hz 节拍推进秒、分、时、日、月和年。

```text
LXTAL 32.768 kHz
        ↓
异步预分频 0x7F
        ↓
同步预分频 0xFF
        ↓
1 Hz，每秒一次
        ↓
RTC 日历寄存器：年月日时分秒
```

`rtc_pre_config()` 的教学重写如下：

~~~c
void rtc_pre_config(void)
{
    /* 复位备份域，确保时钟源切换处于可控状态 */
    rcu_bkp_reset_enable();
    rcu_bkp_reset_disable();

    /* 打开外部 32.768 kHz 低速晶振，并等待稳定 */
    rcu_osci_on(RCU_LXTAL);
    if (SUCCESS != rcu_osci_stab_wait(RCU_LXTAL))
        return;

    /* 选择 LXTAL 作为 RTC 时钟源 */
    rcu_rtc_clock_config(RCU_RTCSRC_LXTAL);
    rcu_periph_clock_enable(RCU_RTC);
    rtc_register_sync_wait();
}
~~~

这里的每一步都有因果关系：没有低速振荡，RTC 没有输入节拍；没有选择 RTC 时钟源，外部晶振不会进入 RTC；没有同步等待，CPU 可能在 RTC 的影子寄存器还没有更新完成时读取旧值。驱动函数看起来只是几行 API，背后却是在协调两个不同的时钟域。

## 2. 把 32.768 kHz 分成每秒一次

预分频器的数值表示“除以数值加一”，不是直接表示除以数值。工程定义：

~~~c
#define RTC_ASYNC_PRESCALER    0x7F
#define RTC_SYNC_PRESCALER     0xFF

static void rtc_parameter_prepare(void)
{
    rtc_initpara.factor_asyn = RTC_ASYNC_PRESCALER;
    rtc_initpara.factor_syn  = RTC_SYNC_PRESCALER;
    rtc_initpara.display_format = RTC_24HOUR;
    rtc_initpara.am_pm = RTC_AM;
}
~~~

计算过程为：

```text
fRTC = 32768 ÷ ((0x7F + 1) × (0xFF + 1))
     = 32768 ÷ (128 × 256)
     = 1 Hz
```

32.768 kHz 等于 `2^15 Hz`，适合通过二进制分频准确得到 1 Hz。异步分频先降低输入节拍，减少后级同步逻辑工作频率；同步分频继续把节拍变成日历逻辑需要的频率。

如果分频总乘积不是 32768，RTC 的“1 秒”就不再是真实的一秒；如果外部晶振频率与设计值不同，长时间运行会产生走快或走慢。调试时要区分“读取逻辑错误”和“晶振频率误差”。

## 3. 为什么要用备份寄存器判断首次配置

RTC 的时间寄存器和备份寄存器属于备份域。普通软件复位不会自动代表“时间丢失”，所以驱动需要一个可以跨复位保留的标志来判断是否需要写入默认年月日时分秒。

```text
上电或备份域被清空
        ↓ RTC_BKP0 不匹配
第一次初始化：rtc_pre_config() → rtc_setup()
        ↓ 初始化成功
写入 RTC_BKP_INIT_VALUE
        ↓
后续普通复位：只恢复访问并等待同步，不覆盖当前时间
```

`RTC_Init()` 的教学模型：

~~~c
void RTC_Init(void)
{
    rcu_periph_clock_enable(RCU_PMU);
    pmu_backup_write_enable();

    if (RTC_BKP0 != RTC_BKP_INIT_VALUE)
    {
        /* 第一次配置：选择时钟源，再写入默认日历 */
        rtc_pre_config();
        rtc_setup();
    }
    else
    {
        /* 后续复位：不覆盖时间，只恢复访问并等待同步 */
        rcu_periph_clock_enable(RCU_RTC);
        rtc_register_sync_wait();
    }

    rcu_all_reset_flag_clear();
}
~~~

备份标志只回答一个问题：驱动是否已经执行过初始化。它不等于“时间绝对正确”。如果设备长时间没有备用电源、晶振没有起振、用户手动修改了系统时间，应用仍然需要提供校时和有效性检查机制。

## 4. 从 GD32 库到项目驱动接口

GD32 标准外设库已经提供 `rtc_init()`、`rtc_current_time_get()` 和 `rtc_register_sync_wait()` 等底层函数。项目的 `RTC.c` 再向应用层提供更稳定、更容易理解的接口，应用层不需要知道 RTC 寄存器的位域布局。

`RTC.h` 中的项目对外接口如下：

~~~c
#ifndef __RTC_H
#define __RTC_H

#include "HeaderFiles.h"

extern volatile uint8_t g_rtc_wakeup_flag;

void RTC_Init(void);
void rtc_pre_config(void);
void rtc_setup(void);
void rtc_set_time(uint16_t year, uint8_t month, uint8_t date,
                  uint8_t hour, uint8_t minute, uint8_t second);
void rtc_get_time(rtc_parameter_struct *rtc_time);
void rtc_show_time(void);

#endif
~~~

分层关系如下：

```text
gd32f4xx_rtc.h：寄存器与结构体
        ↓
RTC.c：时钟、备份和 BCD 封装
        ↓
RTC.h：项目对外函数声明
        ↓
APP_Task.c：时间戳和业务数据
APP_Ascll.c：明文时间命令
APP_TF.c：按日期生成文件名
```

底层库负责“寄存器怎样写”；RTC 驱动负责“工程怎样初始化和转换”；应用层负责“时间要显示、传输、记录还是用于唤醒”。如果在 `rtc_get_time()` 中直接写 OLED 文案，驱动就会被某一个应用绑死。

## 5. BCD、设置、读取和打印

RTC 日历寄存器常以 BCD 形式存储十进制数字。例如十进制 26 用 BCD 表示为 `0x26`，而不是二进制整数 26 的 `0x1A`。底层库按照 BCD 约定写入和读取，项目驱动在接口边界把它转换为更适合 C 语言运算和显示的十进制字段。

~~~c
static uint8_t rtc_dec_to_bcd(uint8_t value)
{
    return (uint8_t)(((value / 10U) << 4) | (value % 10U));
}

static uint8_t rtc_bcd_to_dec(uint8_t value)
{
    return (uint8_t)(((value >> 4) * 10U) + (value & 0x0FU));
}

/* 26 → 0x26；0x26 → 26 */
~~~

`rtc_set_time(2026, 8, 18, 14, 30, 0)` 接收人类习惯的十进制参数，驱动负责计算星期、转换 BCD、调用 `rtc_init()` 并更新备份标志。

`rtc_get_time(&time)` 先调用底层 `rtc_current_time_get()`，再把年、月、日、时、分、秒转换为十进制，供应用层直接使用。

~~~c
void rtc_get_time(rtc_parameter_struct *rtc_time)
{
    if (rtc_time == NULL)
        return;

    rtc_current_time_get(rtc_time);
    rtc_time->year = rtc_bcd_to_dec(rtc_time->year);
    rtc_time->month = rtc_bcd_to_dec(rtc_time->month);
    rtc_time->date = rtc_bcd_to_dec(rtc_time->date);
    rtc_time->hour = rtc_bcd_to_dec(rtc_time->hour);
    rtc_time->minute = rtc_bcd_to_dec(rtc_time->minute);
    rtc_time->second = rtc_bcd_to_dec(rtc_time->second);
}

void rtc_show_time(void)
{
    rtc_parameter_struct time;

    rtc_get_time(&time);
    my_printf(USART0,
              "Current time: 20%02u-%02u-%02u %02u:%02u:%02u\r\n",
              time.year, time.month, time.date,
              time.hour, time.minute, time.second);
}
~~~

`rtc_show_time()` 是一个很好的应用入口示例：它不直接访问 `RTC_TIME`、`RTC_DATE` 等寄存器，而是调用驱动读取结构体，再通过项目已有的 `my_printf(USART0, ...)` 输出。这样串口输出改变时，不需要把寄存器逻辑重新写一遍。

## 6. 为什么应用层还要使用 Unix 时间戳

年月日时分秒适合给人看，但不适合直接比较。例如“2026 年 8 月 18 日 23:59:59”和“2026 年 8 月 19 日 00:00:01”跨过了日期边界，若分别比较六个字段，代码会变得复杂。Unix 时间戳把时间转换成从 1970-01-01 00:00:00 开始累计的秒数，两个时间相减就可以得到秒级间隔。

```text
总秒数 = 完整天数 × 86400
       + 当天小时 × 3600
       + 当天分钟 × 60
       + 当天秒
```

`bw_get_time()` 的教学重写：

~~~c
static uint8_t bw_is_leap_year(uint16_t year)
{
    if ((year % 400U) == 0U)
        return 1U;
    if ((year % 100U) == 0U)
        return 0U;
    return ((year % 4U) == 0U) ? 1U : 0U;
}

uint32_t bw_get_time(void)
{
    rtc_parameter_struct time;
    uint32_t days = 0U;
    uint16_t year;
    uint16_t current_year;
    uint8_t month;

    rtc_get_time(&time);
    year = (uint16_t)(2000U + time.year);

    for (current_year = 1970U; current_year < year; current_year++)
        days += (bw_is_leap_year(current_year) != 0U) ? 366U : 365U;
    for (month = 1U; month < time.month; month++)
        days += bw_month_days(year, month);
    days += (uint32_t)(time.date - 1U);

    return days * 86400U
         + (uint32_t)time.hour * 3600U
         + (uint32_t)time.minute * 60U
         + time.second;
}
~~~

这段算法有三个容易漏掉的边界：

1. RTC 工程字段中的 `year` 是相对 2000 年的两位年份，需要加回 2000。
2. 日期从 1 开始计数，累计当前月之前的天数后还要加 `date - 1`。
3. 二月天数取决于闰年。

`bw_set_time()` 需要把时间戳反向拆分：先取出完整天数和当天剩余秒数，再逐年、逐月扣除天数，最后调用 `rtc_set_time()`。

~~~c
void bw_set_time(uint32_t seconds)
{
    uint32_t days = seconds / 86400U;
    uint32_t remain = seconds % 86400U;
    uint16_t year = 1970U;
    uint8_t month = 1U;

    while (days >= bw_year_days(year))
    {
        days -= bw_year_days(year);
        year++;
    }

    while (days >= bw_month_days(year, month))
    {
        days -= bw_month_days(year, month);
        month++;
    }

    rtc_set_time(year, month, (uint8_t)(days + 1U),
                 (uint8_t)(remain / 3600U),
                 (uint8_t)((remain % 3600U) / 60U),
                 (uint8_t)(remain % 60U));
}
~~~

时间戳解决的是“如何连续计算时间”，没有解决“RTC 是否已经校准”。如果设备初始时间错误，转换算法可以非常准确地计算错误时间。因此设备仍然要提供首次校时、协议校时或人工校时入口。

## 7. 应用层：让协议可以读取和修改 RTC

底层驱动只提供设置和读取，真正的设备还需要把时间接入协议。当前工程的自定义协议使用 32 位大端 Unix 时间戳传输：设置命令携带 4 字节时间戳，设备调用 `bw_set_time()`；读取命令调用 `bw_get_time()`，再通过 `bw_Content()` 和 `RS485_Printf()` 回复。

~~~c
case BW_COMMAND_SET_TIME:
    /* 请求内容必须是 4 字节大端 Unix 时间戳 */
    if (bw_request.content_len != 4U)
    {
        bw_send_error();
    }
    else
    {
        bw_set_time(bw_get_u32(bw_request.content));
        bw_send_ok(bw_request.command);
    }
    return 1U;

case BW_COMMAND_GET_TIME:
{
    uint32_t value32 = bw_get_time();

    bw_content_start();
    bw_Content(BW_CONTENT_U32, &value32, 1U);
    bw_send_reply(BW_TYPE_ACK, bw_request.command,
                  bw_content, (uint8_t)bw_content_len);
    return 1U;
}
~~~

调用链为：

```text
UART/RS485 收到请求
        ↓
RS485_Buffer、RS485_Len、RS485_Flag
        ↓
End_Task() 和协议解析函数
        ↓
bw_set_time() 或 bw_get_time()
        ↓
RTC 驱动
        ↓
bw_Content()、bw_send_reply()、RS485_Printf()
```

协议层只负责得到命令字、长度和内容，不直接写 RTC 寄存器。涉及波特率切换或复位时，要先等待回复发送完成后再执行。

## 8. 明文协议设置时间

`APP_Ascll.c` 中的明文协议可以把时间写成：

```text
command:set_time=2026-08-18 14:30:00
```

解析后检查年、月、日、时、分、秒的范围，再调用同一个 `rtc_set_time()`。二进制协议适合稳定设备通信，明文协议适合串口助手调试，但两者最后都应该汇聚到同一个 RTC 驱动接口，避免出现两套时间设置规则。

~~~c
static uint8_t ac_set_time(const char *text)
{
    unsigned int year, month, date;
    unsigned int hour, minute, second;
    char tail;

    if (text == NULL)
        return 0U;
    if (sscanf(text, "%u-%u-%u %u:%u:%u%c",
               &year, &month, &date,
               &hour, &minute, &second, &tail) != 6)
        return 0U;

    if (year < 2000U || year > 2099U)
        return 0U;
    if (month == 0U || month > 12U)
        return 0U;
    if (date == 0U || date > ac_month_days((uint16_t)year, (uint8_t)month))
        return 0U;
    if (hour > 23U || minute > 59U || second > 59U)
        return 0U;

    rtc_set_time((uint16_t)year, (uint8_t)month, (uint8_t)date,
                 (uint8_t)hour, (uint8_t)minute, (uint8_t)second);
    return 1U;
}
~~~

## 9. 报警记录、Flash 和 SD 文件名

时间真正产生价值，往往是在“某件事发生过”时把它记下来。报警记录不应只保存通道号和数值，还应该保存发生时刻；SD 卡文件名也可以使用当前日期，方便按天查找数据。RTC 因此成为 Flash、SD 和业务记录之间的共同时间源。

~~~c
typedef struct
{
    uint32_t time;       /* Unix 时间戳 */
    uint8_t channel;     /* 发生报警的通道 */
    float limit;         /* 报警阈值 */
    float value;         /* 触发时的实际值 */
} BW_AlarmRecord_t;

static void bw_alarm_save_record(uint8_t channel,
                                 float limit, float value)
{
    BW_AlarmRecord_t record;

    record.time = bw_get_time();
    record.channel = channel;
    record.limit = limit;
    record.value = value;

    /* 教学模型：真实地址、擦除粒度和掉电策略需按工程定义 */
    spi_flash_buffer_erase(BW_ALARM_DATA_ADDRESS, sizeof(record));
    spi_flash_buffer_write((uint8_t *)&record,
                           BW_ALARM_DATA_ADDRESS,
                           sizeof(record));
}
~~~

这里再次体现了分层：`bw_alarm_save_record()` 决定“发生报警时要记录什么”，`bw_get_time()` 决定“如何得到当前时刻”，SPI Flash 驱动决定“如何擦除和写入物理存储”。如果把三件事写在同一个函数里，后面换成 SD 卡或修改文件格式时就会很难维护。

需要注意：RTC 每秒变化，不意味着每秒都要擦写 Flash。实时数据可以留在 RAM，只有报警上升沿、配置变化或定时批量保存时才写入非易失存储。

`APP_TF.c` 会读取 RTC 字段，生成固定名称、日期名称、日期时间名称或设备 ID 相关的文件名。文件名是应用层格式化结果，不是 RTC 底层寄存器的内容。

## 10. OLED 显示与任务调度

OLED 显示时间时，不能把每一次秒变化都理解成“立刻刷新整块屏幕”。比较好的任务设计是：RTC 负责提供数据，显示任务按自己的周期读取结构体并更新界面；I²C 刷屏可能耗时，应该放在普通任务中，不要塞进 RTC 或串口中断。

~~~c
void RTC_Display_Task(void)
{
    static uint8_t last_second = 0xFFU;
    rtc_parameter_struct time;

    rtc_get_time(&time);
    if (time.second == last_second)
        return;
    last_second = time.second;

    OLED_ClearArea(0, 0, 128, 16);
    oled_printf(0, 0, "%04u-%02u-%02u",
                (uint16_t)(2000U + time.year),
                time.month, time.date);
    oled_printf(0, 2, "%02u:%02u:%02u",
                time.hour, time.minute, time.second);
    OLED_Refresh();
}
~~~

这段代码是应用层教学模型，重点不是要求照抄某个 OLED 函数，而是观察任务边界：读取 RTC 后先判断秒是否变化，避免同一秒内重复刷屏；真正的显示函数仍然沿用 OLED 课程中已经学习的 `oled_printf()` 和 `OLED_Refresh()`。如果设备还要显示 ADC、报警和通信状态，应当设计页面刷新策略，而不是让多个任务同时清屏。

## 11. 把 RTC 放回完整工程

当前工程在 `Function.c` 的初始化链中先完成外设，再完成 RTC 和应用状态，然后开放协议任务。教学模型如下：

~~~c
void System_Peripheral_Init(void)
{
    LED_Init();
    Key_Init();
    USART0_Init();
    ADC_Sampling_Init();
    DAC_PA4_Init();
    spi_flash_init();
    RTC_Init();

    APP_Task_Init();
    APP_Modbus_Init();
    APP_Ascll_Init();
}

void UsrFunction(void)
{
    Key_Stat();
    RS485_Task();
    RTC_Display_Task();
    BW_Task();
    AC_Task();
    Flash_Task();
}
~~~

初始化先后有意义：应用任务如果在 RTC 尚未准备好时读取时间，得到的可能是未同步或未校准数据；协议如果在业务状态恢复前就接收设置命令，也可能覆盖尚未加载完成的参数。`Function.c:34-37` 的初始化顺序，正是把外设、应用状态和协议入口按依赖关系串起来。

## 12. 调试与实验验收

### 12.1 常见故障

1. **时间完全不走**：检查 LXTAL 是否起振、`rcu_osci_stab_wait(RCU_LXTAL)` 是否成功、RTC 时钟源是否选择正确，以及是否忘记打开 `RCU_RTC`。
2. **每次复位都回到默认时间**：检查 `RTC_BKP0` 是否被备份域复位、是否每次都无条件调用 `rtc_setup()`，以及备用电源和硬件连接是否满足设计。
3. **年份或月份显示异常**：确认底层 BCD 与应用层十进制转换只做一次；检查显示时是否正确加回 2000。
4. **时间戳跨月底错误**：测试闰年、2 月 28/29 日、大小月、跨年和当天 23:59:59 到次日 00:00:00，检查 `date - 1` 与月份天数表。
5. **协议校时后 OLED 没变化**：确认协议已经调用 `rtc_set_time()`，显示任务是否读取同一个 RTC，是否因为“秒未变化”判断而暂时没有刷新页面。
6. **日志时间相同或倒退**：检查记录是否取自同一个 `bw_get_time()`，是否在时间校准时允许业务继续写入，以及 Flash/SD 写入是否发生在时间读取之前。

### 12.2 实验任务

#### 实验 1：串口显示 RTC

完成 `RTC_Init()` 后周期调用 `rtc_show_time()`，使用串口助手观察时间每秒变化一次。

验收标准：复位后时间不回到默认值，输出格式稳定。

#### 实验 2：人工校时

通过 `rtc_set_time()` 写入一个明确时间，再读取验证年月日、星期和时分秒。

验收标准：设置后得到正确时间，跨分钟和跨日继续递增。

#### 实验 3：协议与时间戳

实现读取时间戳、设置时间戳，并把同一时间同时输出到串口和 OLED。

验收标准：串口显示、OLED 显示和日志记录使用同一时间源。

#### 实验 4：边界测试

测试闰年 2 月、月底、跨年和错误日期输入，记录每次输入、驱动结果和最终显示。

验收标准：非法日期被拒绝，合法日期能够正确进入 RTC。

### 12.3 自测题

**问题：为什么不能把 RTC 的时间直接当成普通二进制整数显示？**

答案：因为 RTC 日历字段可能以 BCD 表示，需要先转换为十进制。底层寄存器和标准库可能按 BCD 保存字段，驱动接口应当把它转换成应用层能够直接计算和显示的十进制值。

## 本课总结

RTC 的学习链条可以压缩成下面这句话：

```text
LXTAL → 预分频 → 1 Hz → 日历寄存器
      → RTC.c 驱动 → rtc_get_time()
      → 时间戳/字符串/协议/显示/日志
```

当时间不正确时，应按这条链从前往后检查，而不是直接修改显示代码。先确认时钟源，再确认分频和同步；再确认首次初始化和备份标志；然后确认 BCD 转换；最后确认协议、OLED、Flash 或 SD 的应用格式。

下一课是 SD 卡与 FATFS，课件入口为 HTML+Markdown/嵌入式开发：SD卡与FATFS/HTML/index.html。之后继续低功耗与唤醒管理、Bootloader 与升级流程。本课只完成 RTC，不包含 PID、电机或其他电赛扩展内容。

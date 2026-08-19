#include "low_power.h"

/*
 * GD32F470 实机版本。
 * 放置位置：081501/APP/Driver/LowPower/low_power.c
 * 依赖：HeaderFiles.h 中已经包含 GD32 外设库、RTC、KEY、USART 和 Function。
 */

static void low_power_rtc_prepare(uint16_t rtc_seconds)
{
    uint32_t wakeup_ticks;

    /* 0 秒没有明确的唤醒语义，直接拒绝，避免 N - 1 下溢。 */
    if (rtc_seconds == 0U)
        return;

    rcu_periph_clock_enable(RCU_PMU);
    pmu_backup_write_enable();

    /* 先关闭旧配置，再清除 RTC 和 EXTI 的挂起标志。 */
    rtc_wakeup_disable();
    rtc_interrupt_disable(RTC_INT_WAKEUP);
    rtc_flag_clear(RTC_FLAG_WT);
    exti_interrupt_flag_clear(EXTI_22);

    /* RTC Wakeup -> EXTI_22 -> NVIC -> RTC_WKUP_IRQHandler。 */
    exti_init(EXTI_22, EXTI_INTERRUPT, EXTI_TRIG_RISING);
    exti_interrupt_enable(EXTI_22);
    exti_event_enable(EXTI_22);
    nvic_irq_enable(RTC_WKUP_IRQn, 1U, 0U);

    /* LXTAL = 32.768 kHz，DIV16 后为 2048 Hz，计数器写入 N - 1。 */
    wakeup_ticks = ((uint32_t)rtc_seconds * 2048U) - 1U;
    if (wakeup_ticks > 0xFFFFU)
        wakeup_ticks = 0xFFFFU;

    rtc_wakeup_clock_set(WAKEUP_RTCCK_DIV16);
    rtc_wakeup_timer_set((uint16_t)wakeup_ticks);
    rtc_interrupt_enable(RTC_INT_WAKEUP);
    rtc_wakeup_enable();

    g_rtc_wakeup_flag = 0U;
}

static void low_power_rtc_cleanup(void)
{
    rtc_wakeup_disable();
    rtc_interrupt_disable(RTC_INT_WAKEUP);
    rtc_flag_clear(RTC_FLAG_WT);
    exti_interrupt_flag_clear(EXTI_22);
}

void sleep_mode1(uint16_t rtc_seconds)
{
    my_printf(USART0,
              "enter sleep mode rtc=%u\r\n",
              rtc_seconds);
    USART0_WaitTransmitDone();

    low_power_rtc_prepare(rtc_seconds);

    /* 关闭 SysTick 中断，避免刚执行 WFI 就被 1 ms 节拍唤醒。 */
    SysTick->CTRL &= ~SysTick_CTRL_TICKINT_Msk;

    /* 普通睡眠：CPU 停止取指，唤醒后从下一条指令继续。 */
    pmu_to_sleepmode(WFI_CMD);

    SysTick->CTRL |= SysTick_CTRL_TICKINT_Msk;
    low_power_rtc_cleanup();

    my_printf(USART0, "exit sleep mode\r\n");
}

void sleep_mode2(uint16_t rtc_seconds)
{
    /* 清理按键 EXTI，避免旧挂起标志造成伪唤醒。 */
    Key6_Exti_Flag = 0U;
    exti_interrupt_flag_clear(EXTI_0);
    low_power_rtc_prepare(rtc_seconds);

    SysTick->CTRL &= ~SysTick_CTRL_TICKINT_Msk;

    /* 深度睡眠可能改变系统时钟树，返回后必须重新初始化。 */
    pmu_to_deepsleepmode(PMU_LDO_LOWPOWER,
                         PMU_LOWDRIVER_DISABLE,
                         WFI_CMD);

    SystemInit();
    SystemCoreClockUpdate();
    System_Init();

    Key6_Exti_Flag = 0U;
    exti_interrupt_flag_clear(EXTI_0);
    low_power_rtc_cleanup();
}

void sleep_mode3(uint16_t rtc_seconds)
{
    my_printf(USART0,
              "enter standby mode rtc=%u\r\n",
              rtc_seconds);
    USART0_WaitTransmitDone();

    /* PA0 是 WK_UP/FUN_KEY6，配置期间先关闭唤醒脚。 */
    pmu_wakeup_pin_disable();
    pmu_flag_clear(PMU_FLAG_RESET_WAKEUP);
    pmu_flag_clear(PMU_FLAG_RESET_STANDBY);

    low_power_rtc_prepare(rtc_seconds);
    pmu_wakeup_pin_enable();

    /* 待机唤醒通常走复位路径，不保证从此函数下一行继续。 */
    pmu_to_standbymode();
}

void sleep_mode3_check_wakeup(void)
{
    if (pmu_flag_get(PMU_FLAG_STANDBY) == SET)
    {
        my_printf(USART0, "wake from standby mode\r\n");
        pmu_flag_clear(PMU_FLAG_RESET_STANDBY);
    }

    if (pmu_flag_get(PMU_FLAG_WAKEUP) == SET)
        pmu_flag_clear(PMU_FLAG_RESET_WAKEUP);
}

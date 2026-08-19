#include "low_power.h"

static void low_power_rtc_prepare(uint16_t rtc_seconds)
{
    uint32_t wakeup_ticks;

    if (rtc_seconds == 0U) {
        return;
    }

    if (rtc_seconds == 0U) {
        rtc_seconds = 1U;
    }

    rcu_periph_clock_enable(RCU_PMU);
    pmu_backup_write_enable();

    rtc_wakeup_disable();
    rtc_interrupt_disable(RTC_INT_WAKEUP);
    rtc_flag_clear(RTC_FLAG_WT);
    exti_interrupt_flag_clear(EXTI_22);

    exti_init(EXTI_22, EXTI_INTERRUPT, EXTI_TRIG_RISING);
    exti_interrupt_enable(EXTI_22);
    exti_event_enable(EXTI_22);

    nvic_irq_enable(RTC_WKUP_IRQn, 1U, 0U);

    wakeup_ticks = ((uint32_t)rtc_seconds * 2048U) - 1U;
    if (wakeup_ticks > 0xFFFFU) {
        wakeup_ticks = 0xFFFFU;
    }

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
//睡眠模式
//任意中断都能打断
void sleep_mode1(uint16_t rtc_seconds)
{
	my_printf(USART0, "enter sleep mode rtc=%u\r\n", rtc_seconds);
	USART0_WaitTransmitDone();

	low_power_rtc_prepare(rtc_seconds);

	SysTick->CTRL &= ~SysTick_CTRL_TICKINT_Msk;

	pmu_to_sleepmode(WFI_CMD);

	SysTick->CTRL |= SysTick_CTRL_TICKINT_Msk;

	low_power_rtc_cleanup();

	my_printf(USART0, "exit sleep mode\r\n");	
}

//深度睡眠

void sleep_mode2(uint16_t rtc_seconds)
{


    Key6_Exti_Flag = 0;
    exti_interrupt_flag_clear(EXTI_0);
    low_power_rtc_prepare(rtc_seconds);

    SysTick->CTRL &= ~SysTick_CTRL_TICKINT_Msk;

    pmu_to_deepsleepmode(PMU_LDO_LOWPOWER, PMU_LOWDRIVER_DISABLE, WFI_CMD);

    SystemInit();
    SystemCoreClockUpdate();
		System_Init();
		Key6_Exti_Flag = 0;
		exti_interrupt_flag_clear(EXTI_0);
    low_power_rtc_cleanup();

}

//待机
void sleep_mode3(uint16_t rtc_seconds)
{
    my_printf(USART0, "enter standby mode rtc=%u\r\n", rtc_seconds);
    USART0_WaitTransmitDone();

    pmu_wakeup_pin_disable();//先关闭PA0 防止干扰

    pmu_flag_clear(PMU_FLAG_RESET_WAKEUP);//清除之前残留的唤醒/待机标志
    pmu_flag_clear(PMU_FLAG_RESET_STANDBY);

    low_power_rtc_prepare(rtc_seconds);
    pmu_wakeup_pin_enable();//使能PA0

		pmu_to_standbymode();//进入待机

}
//验证是从mode3过来的
void sleep_mode3_check_wakeup(void)
{
    if(SET == pmu_flag_get(PMU_FLAG_STANDBY))//验证PMU标志位
    {
        my_printf(USART0, "wake from standby mode\r\n");
        pmu_flag_clear(PMU_FLAG_RESET_STANDBY);
    }

    if(SET == pmu_flag_get(PMU_FLAG_WAKEUP))//清除唤醒标志位
    {
        pmu_flag_clear(PMU_FLAG_RESET_WAKEUP);
    }
}

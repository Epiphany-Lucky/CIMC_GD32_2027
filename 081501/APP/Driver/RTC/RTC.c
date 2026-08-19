#include "RTC.h"

#define RTC_BKP_INIT_VALUE      0x32F0

#define RTC_ASYNC_PRESCALER    0x7F
#define RTC_SYNC_PRESCALER     0xFF

rtc_parameter_struct rtc_initpara;
volatile uint8_t g_rtc_wakeup_flag = 0;

static uint8_t rtc_dec_to_bcd(uint8_t value)
{
    return (uint8_t)(((value / 10) << 4) | (value % 10));
}

static uint8_t rtc_bcd_to_dec(uint8_t value)
{
    return (uint8_t)(((value >> 4) * 10) + (value & 0x0F));
}

static uint8_t rtc_calc_weekday(uint16_t year, uint8_t month, uint8_t date)
{
    static const uint8_t month_table[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    uint16_t full_year;
    uint16_t calc_year;
    uint8_t weekday;

    full_year = (year < 100) ? (uint16_t)(2000 + year) : year;
    calc_year = full_year;

    if (month < 3) 
		{
        calc_year--;
    }

    weekday = (uint8_t)((calc_year + calc_year / 4 - calc_year / 100 + calc_year / 400 + month_table[month - 1] + date) % 7);

    return (weekday == 0) ? RTC_SUNDAY : weekday;
}

//初始化 RTC：第一次上电配置 RTC，后续复位不重复设置时间
void RTC_Init(void)
{
    rcu_periph_clock_enable(RCU_PMU);
    pmu_backup_write_enable();

    if (RTC_BKP0 != RTC_BKP_INIT_VALUE) 
		{
        rtc_pre_config();
        rtc_setup();
    } else 
		{
        rcu_periph_clock_enable(RCU_RTC);
        rtc_register_sync_wait();
    }

    rcu_all_reset_flag_clear();
}

//配置 RTC 时钟源：使用外部 32.768kHz 晶振 LXTAL
void rtc_pre_config(void)
{
    rcu_bkp_reset_enable();
    rcu_bkp_reset_disable();

    rcu_osci_on(RCU_LXTAL);

    if (SUCCESS != rcu_osci_stab_wait(RCU_LXTAL)) 
		{
        return;
    }

    rcu_rtc_clock_config(RCU_RTCSRC_LXTAL);
    rcu_periph_clock_enable(RCU_RTC);
    rtc_register_sync_wait();
}

//设置 RTC 默认日期和时间
void rtc_setup(void)
{
    rtc_initpara.factor_asyn = RTC_ASYNC_PRESCALER;
    rtc_initpara.factor_syn  = RTC_SYNC_PRESCALER;

    rtc_initpara.year = rtc_dec_to_bcd(26);
    rtc_initpara.month = RTC_MAY;
    rtc_initpara.date = rtc_dec_to_bcd(23);
    rtc_initpara.day_of_week = RTC_SATURDAY;

    rtc_initpara.display_format = RTC_24HOUR;
    rtc_initpara.am_pm = RTC_AM;

    rtc_initpara.hour = rtc_dec_to_bcd(14);
    rtc_initpara.minute = rtc_dec_to_bcd(30);
    rtc_initpara.second = rtc_dec_to_bcd(0);

    if (SUCCESS == rtc_init(&rtc_initpara)) 
		{
        RTC_BKP0 = RTC_BKP_INIT_VALUE;
    }
}

//重新设置 RTC 时间
void rtc_set_time(uint16_t year,uint8_t month,uint8_t date,uint8_t hour,uint8_t minute,uint8_t second)
{
    rcu_periph_clock_enable(RCU_PMU);
    pmu_backup_write_enable();

    rtc_initpara.factor_asyn = RTC_ASYNC_PRESCALER;
    rtc_initpara.factor_syn  = RTC_SYNC_PRESCALER;

    rtc_initpara.year = rtc_dec_to_bcd((uint8_t)(year % 100));
    rtc_initpara.month = rtc_dec_to_bcd(month);
    rtc_initpara.date = rtc_dec_to_bcd(date);
    rtc_initpara.day_of_week = rtc_calc_weekday(year, month, date);

    rtc_initpara.display_format = RTC_24HOUR;
    rtc_initpara.am_pm = RTC_AM;

    rtc_initpara.hour = rtc_dec_to_bcd(hour);
    rtc_initpara.minute = rtc_dec_to_bcd(minute);
    rtc_initpara.second = rtc_dec_to_bcd(second);

    if (SUCCESS == rtc_init(&rtc_initpara)) 
		{
        RTC_BKP0 = RTC_BKP_INIT_VALUE;
    }
}

//读取当前 RTC 时间
void rtc_get_time(rtc_parameter_struct *rtc_time)
{
    if (rtc_time == NULL) 
		{
        return;
    }

    rtc_current_time_get(rtc_time);
    rtc_time->year = rtc_bcd_to_dec(rtc_time->year);
    rtc_time->month = rtc_bcd_to_dec(rtc_time->month);
    rtc_time->date = rtc_bcd_to_dec(rtc_time->date);
    rtc_time->hour = rtc_bcd_to_dec(rtc_time->hour);
    rtc_time->minute = rtc_bcd_to_dec(rtc_time->minute);
    rtc_time->second = rtc_bcd_to_dec(rtc_time->second);
}

//打印当前 RTC 时间
void rtc_show_time(void)
{
    rtc_get_time(&rtc_initpara);

    my_printf(USART0,"\r\nCurrent time: 20%02u-%02u-%02u %02u:%02u:%02u\r\n",rtc_initpara.year,rtc_initpara.month,rtc_initpara.date,rtc_initpara.hour,rtc_initpara.minute,rtc_initpara.second);
}

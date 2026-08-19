#ifndef __RTC_H
#define __RTC_H

#include "HeaderFiles.h"

extern volatile uint8_t g_rtc_wakeup_flag;

void RTC_Init(void);
void rtc_pre_config(void);
void rtc_setup(void);
void rtc_set_time(uint16_t year,uint8_t month,uint8_t date,uint8_t hour,uint8_t minute,uint8_t second);
void rtc_get_time(rtc_parameter_struct *rtc_time);
void rtc_show_time(void);




#endif

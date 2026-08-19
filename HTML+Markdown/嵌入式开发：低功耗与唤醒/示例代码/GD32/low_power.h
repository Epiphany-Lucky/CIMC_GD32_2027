#ifndef __LOW_POWER_H
#define __LOW_POWER_H

#include "HeaderFiles.h"

/*
 * 低功耗接口：调用者只需要选择模式和 RTC 秒数。
 * 具体的 RTC/EXTI/NVIC/PMU 配置集中在 low_power.c 中。
 */
void sleep_mode1(uint16_t rtc_seconds);
void sleep_mode2(uint16_t rtc_seconds);
void sleep_mode3(uint16_t rtc_seconds);
void sleep_mode3_check_wakeup(void);

#endif

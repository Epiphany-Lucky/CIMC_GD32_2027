#ifndef __LOW_POWER_H
#define __LOW_POWER_H

#include "HeaderFiles.h"
void sleep_mode1(uint16_t rtc_seconds);
void sleep_mode2(uint16_t rtc_seconds);
void sleep_mode3(uint16_t rtc_seconds);
void sleep_mode3_check_wakeup(void);

#endif

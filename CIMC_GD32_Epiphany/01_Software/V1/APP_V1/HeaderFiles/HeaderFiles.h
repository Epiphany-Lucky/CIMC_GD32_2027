#ifndef __HEADERFILES_H
#define __HEADERFILES_H


#include "gd32f4xx.h"
#include "gd32f4xx_libopt.h"
#include "systick.h"
#include <stdio.h>
#include <stdint.h>
#include <stdarg.h>
#include "string.h"



#include "Function.h"     // 执行函数
#include "LED.h"           // LED 
#include "KEY.h"           // KEY
#include "USART.h"         // USART0
#include "ADC.h"           // 板载 ADC0/PC0 与 DAC 回读 ADC1/PC1
#include "DAC.h"           // DAC0_OUT0
#include "OLED.h"          // OLED
#include "FLASH.h"         // 外部 GD25Q40E SPI Flash


#include "APP_KEY.h"
#include "APP_LED.h"
#include "APP_UART.h"
#include "APP_RS485.h"
#include "APP_ADC.h"
#include "APP_OLED.h"
#include "APP_FLASH.h"

#endif



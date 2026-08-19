#ifndef __HEADERFILES_H
#define __HEADERFILES_H

//固件库
#include "gd32f4xx.h"
#include "gd32f4xx_libopt.h"
#include "systick.h"
#include <stdio.h>
#include <stdint.h>
#include "string.h"
#include "Function.h"     //用户功能函数
#include <stddef.h>
#include <stdlib.h>
#include <stdarg.h>
#include "math.h"
#include <stdbool.h>

//硬件库
#include "oled.h"
//#include "oledfont.h"
#include "LED.h"       // LED 
#include "ADC.h"
#include "USART.h"
#include "low_power.h"//低功耗
#include "key.h"//按键
#include "SPI_FLASH.h"//外部flash
#include "RTC.h"
#include "Bootloader_define.h"
#include "Boot_Flash.h"
#include "spi2_ad3344.h"
#include "gd30ad3344.h"
#include "TF.h"

//协议层
#include "Send_Ask.h"
#include "boot_crc32.h"
#include "Modbus.h"
#include "Ascll.h"

//APP
#include "APP_Led.h"
#include "APP_AD3344.h"
#include "APP_INAD3344.h"
#include "APP_Usart.h"
#include "APP_ADDA.h"
#include "APP_low_power.h"
#include "APP_Flash.h"
#include "APP_Modbus.h"
#include "APP_Ascll.h"
#include "APP_End.h"
#include "APP_TF.h"

#endif




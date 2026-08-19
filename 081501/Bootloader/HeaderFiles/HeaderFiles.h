#ifndef __HEADERFILES_H
#define __HEADERFILES_H

//系统函数
#include "gd32f4xx.h"
#include "gd32f4xx_libopt.h"
#include "systick.h"
#include <stdio.h>
#include <stdint.h>
#include "string.h"
#include "Function.h"     // 执行函数
#include <stddef.h>
#include <stdlib.h>
#include <stdarg.h> 
#include <stdbool.h>

//硬件库
#include "Bootloader_define.h"
#include "Bootloader.h"
#include "boot_flash.h"
#include "boot_param.h"
#include "boot_param.h"
#include "oled.h"
#include "Usart.h"

//协议库
#include "boot_crc32.h"
#include "Send_Ask.h"

//APP
#include "APP_Bootloader.h"


#endif



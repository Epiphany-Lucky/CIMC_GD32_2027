#ifndef __FUNCTION_H
#define __FUNCTION_H

/************************* 头文件 *************************/

#include "HeaderFiles.h"

/************************* 类型定义 *************************/

typedef struct {
    void (*task_func)(void);
    uint32_t rate_ms;
    uint32_t last_run;
} task_t;

/************************* 宏定义 *************************/


/************************ 变量声明 ************************/

extern uint8_t task_num;

/************************ 函数声明 ************************/

/* task stubs */
void adc_task(void);
void oled_task(void);
void btn_task(void);
void uart_task(void);
void rtc_task(void);

void System_Init(void);      	// 系统初始化
void UsrFunction(void);         // 用户函数
void Init_LED_Stat(void);		// 系统初始化时LED显示状态

#endif





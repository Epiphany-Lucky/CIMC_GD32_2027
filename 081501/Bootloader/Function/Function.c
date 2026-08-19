#include "Function.h"

uint8_t task_num;

/* 静态任务表：函数指针、运行周期(ms)、上次运行时间 */
static task_t scheduler_task[] =
{
	 {Boot_Update, 1, 0},

};



void System_Init(void)
{
	systick_config();     // 时钟配置
	OLED_Init();


	
	task_num = sizeof(scheduler_task) / sizeof(task_t);
}


void UsrFunction(void)
{
    uint8_t i;
    uint32_t now_time;

    now_time = get_system_ms();

    for (i = 0; i < task_num; i++)
    {
        if ((uint32_t)(now_time - scheduler_task[i].last_run) >= scheduler_task[i].rate_ms)
        {
            scheduler_task[i].last_run = now_time;
            scheduler_task[i].task_func();
        }
    }
}




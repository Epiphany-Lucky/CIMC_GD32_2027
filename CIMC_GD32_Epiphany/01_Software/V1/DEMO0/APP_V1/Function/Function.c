#include "Function.h"

#include "USART.h"

uint8_t task_num;

typedef struct
{
    void (*task_func)(void);
    uint32_t rate_ms;
    uint32_t last_run;
} TASK_T;

static TASK_T Scheduler_Task[] =
    {
        {APP_Key_Task, 10U, 0U},
        {APP_LED_Task, 500U, 0U},
        {Uart_Task, 10U, 0U},
        {RS485_Rx_Task, 10U, 0U},
        {RS485_Task, 1000, 0}};

void System_Init(void)
{
    systick_config(); // 系统时钟配置
    task_num = sizeof(Scheduler_Task) / sizeof(TASK_T);
}

void UsrFunction(void)
{
    uint8_t i;
    for (i = 0U; i < task_num; i++)
    {

        uint32_t now_time = get_system_ms();

        if (now_time >= Scheduler_Task[i].rate_ms +
                            Scheduler_Task[i].last_run)
        {
            Scheduler_Task[i].last_run = now_time;
            Scheduler_Task[i].task_func();
        }
    }
}

/****************************End*****************************/

#include "Function.h"

uint8_t task_num;

typedef struct
{
    void (*task_func)(void);
    uint32_t rate_ms;
    uint32_t last_run;
} TASK_T;

void led_task(void);

static TASK_T Scheduler_Task[] =
    {
        {led_task, 500U, 0U}};

void System_Init(void)
{
    systick_config(); // 时钟配置

    LED_Init(); // LED 初始化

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

void led_task(void)
{
    static uint8_t phase = 0U;

    phase = (uint8_t)!phase;
    ucLed[0] = phase;
    led_disp(ucLed);
}

/****************************End*****************************/

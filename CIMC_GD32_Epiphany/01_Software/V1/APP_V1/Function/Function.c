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

    USART0_Init(USART0_BAUDRATE_DEFAULT); // USART0 初始化
    USART1_Init();                        // USART1/RS485 初始化
    LED_Init();                           // LED 初始化
    Key_Init();                           // KEY 初始化
    APP_Key_Init();                       // APP KEY 初始化
    ADC_Init();                           // 板载 PC0 ADC + PA4/PC1 DAC 回读、DMA 和 TIMER3 初始化
    DAC_PA4_Init();                       // PA4 DAC 初始化
    FLASH_Init();                         // 外部 GD25Q40E SPI Flash 初始化
    APP_OLED_Init();                      // OLED 应用初始化与启动画面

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

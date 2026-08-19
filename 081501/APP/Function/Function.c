#include "Function.h"
#include "APP_Ascll.h"
#include "APP_End.h"
#include "APP_INAD3344.h"
#include "APP_Modbus.h"
#include "APP_TF.h"
#include "APP_Task.h"

uint8_t task_num;

static task_t scheduler_task[] =
    {
			{Key_Stat, KEY_SCAN_PERIOD_MS, 0U},
        {End_Task, 5U, 0U},
        {INAD3344_Task, 1U, 0U},
        {AD3344_task, 100U, 0U},
        {APP_AD3344_CS2_Task, 1U, 0U},
        {md_ji_cun_qi_maker, 20U, 0U},

        {APP_TF_RecordTask, 1000U, 0U},

        {INAAD3344_RS485_Task, 1000, 0}};

void System_Init(void)
{
    systick_config();
    Key_Init();
    LED_Init();
    OLED_Init();
    USART0_Init(115200U);
    ADC_Sampling_Init();
    DAC_PA4_Init();
    spi_flash_init();
    RTC_Init();
    APP_Task_Init();
    APP_Modbus_Init();
    APP_Ascll_Init();
    ad3344_init_ain0_2v048();
    APP_AD3344_CS2_Init();
    INAD3344_Init();
    USART1_Init(bw_get_baudrate(), bw_data_bits, bw_stop_bits, bw_parity);

    APP_TF_Init();

    task_num = sizeof(scheduler_task) / sizeof(task_t);
}

void UsrFunction(void)
{
    uint8_t i;

    for (i = 0U; i < task_num; i++)
    {
        uint32_t now_time = get_system_ms();

        if (now_time >= scheduler_task[i].rate_ms +
                            scheduler_task[i].last_run)
        {
            scheduler_task[i].last_run = now_time;
            scheduler_task[i].task_func();
        }
    }
}

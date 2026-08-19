#include "bootloader.h"


typedef void (*app_entry_t)(void);

#define BL_SRAM_START_ADDR    0x20000000UL
#define BL_SRAM_END_ADDR      0x20030000UL
#define BL_TCM_START_ADDR     0x10000000UL
#define BL_TCM_END_ADDR       0x10010000UL

 //判断APP向量表是否合法 
bool Boot_AppIsValid(void)
{
    uint32_t app_stack;
    uint32_t app_reset;
    uint32_t reset_addr;

    app_stack = *(volatile uint32_t *)BL_APP_START_ADDR;
    app_reset = *(volatile uint32_t *)(BL_APP_START_ADDR + 4UL);
    reset_addr = app_reset & ~1UL;

    if (!((app_stack >= BL_SRAM_START_ADDR && app_stack <= BL_SRAM_END_ADDR) || (app_stack >= BL_TCM_START_ADDR && app_stack <= BL_TCM_END_ADDR)))
    {
        return false;
    }

    if ((app_reset & 1UL) == 0UL)
    {
        return false;
    }

    if (reset_addr < BL_APP_START_ADDR || reset_addr >= BL_APP_START_ADDR + BL_APP_SIZE)
    {
        return false;
    }

    return true;
}

// 跳转到APP 
void Boot_JumpToApp(void)
{
    uint32_t index;
    uint32_t app_stack;
    uint32_t app_reset;
    app_entry_t app_entry;

    app_stack = *(volatile uint32_t *)BL_APP_START_ADDR;
    app_reset = *(volatile uint32_t *)(BL_APP_START_ADDR + 4UL);
    app_entry = (app_entry_t)app_reset;

    __disable_irq();

    SysTick->CTRL = 0;
    SysTick->LOAD = 0;
    SysTick->VAL = 0;

    /* 关闭并清除所有外部中断 */
    for (index = 0; index < 8; index++)
    {
        NVIC->ICER[index] = 0xFFFFFFFFUL;
        NVIC->ICPR[index] = 0xFFFFFFFFUL;
    }

    SCB->VTOR = BL_APP_START_ADDR;

    __set_CONTROL(0);
    __set_PSP(0);
    __set_MSP(app_stack);

    __DSB();
    __ISB();

    __enable_irq();

    app_entry();

    while (1)
    {
    }
}


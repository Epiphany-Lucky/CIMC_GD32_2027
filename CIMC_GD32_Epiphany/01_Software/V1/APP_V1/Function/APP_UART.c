#include "APP_UART.h"

uint8_t My_Printf(const char *string)
{
    uint32_t length;

    if (string == 0)
    {
        return 0U;
    }

    length = (uint32_t)strlen(string);
    if ((length == 0U) || (length > 0xFFFFU))
    {
        return 0U;
    }

    return USART0_DMA_Send((const uint8_t *)string, (uint16_t)length);
}

uint8_t APP_UART_IsSending(void)
{
    return USART0_DMA_IsBusy();
}

void APP_UART_WaitSendDone(void)
{
    USART0_DMA_Wait();
}


void Uart_Task(void)
{
    My_Printf("Hello world!");
}
#include "APP_RS485.h"

#include <string.h>

uint8_t RS485_SendBytes(const uint8_t *data, uint16_t length)
{
    return USART1_DMA_Send(data, length);
}

uint8_t RS485_Printf(const char *string)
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

    return RS485_SendBytes((const uint8_t *)string, (uint16_t)length);
}

uint8_t APP_RS485_IsSending(void)
{
    return USART1_DMA_IsBusy();
}

void APP_RS485_WaitSendDone(void)
{
    USART1_DMA_Wait();
}

void RS485_Task(void)
{
    RS485_Printf("Hello world!");
}

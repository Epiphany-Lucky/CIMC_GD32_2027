#ifndef __APP_UART_H
#define __APP_UART_H

#include "USART.h"

/* User-layer USART0 DMA transmit helpers. */
uint8_t My_Printf(const char *string);
uint8_t APP_UART_IsSending(void);
void APP_UART_WaitSendDone(void);
void Uart_Task(void);
#endif /* __APP_UART_H */

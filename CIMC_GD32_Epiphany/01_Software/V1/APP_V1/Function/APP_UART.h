#ifndef __APP_UART_H
#define __APP_UART_H

#include "USART.h"

/* USART0 超时回传使用的接收缓存和帧间超时时间。 */
#define APP_UART_RX_BUFFER_SIZE 128U
#define APP_UART_TIMEOUT_MS     100U

uint8_t My_Printf(const char *string);
void Uart_Task(void);
#endif /* __APP_UART_H */

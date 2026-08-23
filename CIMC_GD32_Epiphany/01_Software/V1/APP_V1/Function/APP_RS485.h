#ifndef __APP_RS485_H
#define __APP_RS485_H

#include "USART.h"

/* USART1/RS485 超时回传使用的接收缓存和帧间超时时间。 */
#define APP_RS485_RX_BUFFER_SIZE 128U
#define APP_RS485_TIMEOUT_MS     100U

uint8_t RS485_Printf(const char *string);

void RS485_Rx_Task(void);
void RS485_Task(void);

#endif /* __APP_RS485_H */

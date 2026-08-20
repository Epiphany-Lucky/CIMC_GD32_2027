#ifndef __APP_RS485_H
#define __APP_RS485_H

#include "USART.h"

/* 启动一次非阻塞 RS485 二进制发送。 */
uint8_t RS485_SendBytes(const uint8_t *data, uint16_t length);

/* 启动一次非阻塞 RS485 字符串发送。 */
uint8_t RS485_Printf(const char *string);

/* 查询 RS485 DMA 发送是否正在进行。 */
uint8_t APP_RS485_IsSending(void);

/* 等待 RS485 DMA 发送完成并恢复接收状态。 */
void APP_RS485_WaitSendDone(void);

void RS485_Task(void);

#endif /* __APP_RS485_H */

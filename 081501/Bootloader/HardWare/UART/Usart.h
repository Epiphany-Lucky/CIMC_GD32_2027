#ifndef __USART_H
#define __USART_H

#include "HeaderFiles.h"


/* RS485接收缓存：USART1通过DMA接收到的一帧数据存放在这里 */
extern uint8_t       RS485_Buffer[];

/* RS485接收长度：表示 RS485_Buffer 中有效数据的字节数 */
extern __IO uint16_t RS485_Len;

/* RS485接收完成标志：1表示收到一帧完整数据 */
extern __IO uint8_t  RS485_Flag;

/* 初始化RS485串口：USART1，PA2发送，PA3接收，PA1控制收发方向 */
#define RS485_DIR_PORT         GPIOA
#define RS485_DIR_PIN          GPIO_PIN_1

void USART1_Init(uint32_t baudrate);

/* RS485格式化发送，发送前自动切换为发送模式，发送完成后回到接收模式 */
int  RS485_Printf(const char *format, ...);



#endif

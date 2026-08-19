#ifndef __APP_USART_H
#define __APP_USART_H

#include "HeaderFiles.h"


/* 串口0接收缓存和状态 */
extern uint8_t       frame_buf[];
extern __IO uint16_t rx_len;
extern __IO uint8_t  rx_flag;

/* RS485接收缓存：USART1通过DMA接收到的一帧数据存放在这里 */
extern uint8_t       RS485_Buffer[];

/* RS485接收长度：表示 RS485_Buffer 中有效数据的字节数 */
extern __IO uint16_t RS485_Len;

/* RS485接收完成标志：1表示收到一帧完整数据 */
extern __IO uint8_t  RS485_Flag;

/* 初始化RS485串口：USART1，PA2发送，PA3接收，PA1控制收发方向 */
#define RS485_DIR_PORT         GPIOA
#define RS485_DIR_PIN          GPIO_PIN_1



void RS485_Task(void);
/* 串口0用于bootloader*/
//void uart_task(void);
void USART0_WaitTransmitDone(void);//等待一帧数据发完
uint16_t USART0_ReadFrame(uint8_t *out_buf, uint16_t max_len);//读出固件数据流

#endif

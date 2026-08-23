#ifndef __USART_H
#define __USART_H

#include "HeaderFiles.h"

#define USART0_BAUDRATE_DEFAULT 115200U
#define USART_RX_BUFFER_SIZE    128U

#define USART0_GPIO_PORT GPIOA
#define USART0_GPIO_AF   GPIO_AF_7
#define USART0_TX_PIN    GPIO_PIN_9
#define USART0_RX_PIN    GPIO_PIN_10
#define USART0_GPIO_PINS (USART0_TX_PIN | USART0_RX_PIN)

#define USART1_BAUDRATE_DEFAULT 115200U

#define USART1_GPIO_PORT GPIOA
#define USART1_GPIO_AF   GPIO_AF_7
#define USART1_TX_PIN    GPIO_PIN_2
#define USART1_RX_PIN    GPIO_PIN_3
#define USART1_GPIO_PINS (USART1_TX_PIN | USART1_RX_PIN)

/* RS485 方向控制：低电平接收，高电平发送。 */
#define RS485_DE_PORT GPIOA
#define RS485_DE_PIN  GPIO_PIN_1

/* 初始化 USART0：PA9 为 TX，PA10 为 RX，复用 AF7，格式为 8-N-1。 */
void USART0_Init(uint32_t baudrate);

/* 初始化 USART1：PA2 为发送，PA3 为接收，复用 AF7，格式为 8-N-1。 */
void USART1_Init(void);

/* 控制 RS485 收发器的方向。 */
void RS485_DE_SetTransmit(void);
void RS485_DE_SetReceive(void);

/* USART1 TX DMA 接口。 */
uint8_t USART1_DMA_Send(const uint8_t *data, uint16_t length);
uint8_t USART1_DMA_IsBusy(void);
void USART1_DMA_Wait(void);

/* 轮询发送接口，以及由接收中断缓存支撑的非阻塞读取接口。 */
void USART0_SendByte(uint8_t data);
void USART0_SendString(const char *string);
uint8_t USART0_ReadByte(uint8_t *data);
uint8_t USART0_RxOverflowed(void);
void USART0_RxClearOverflow(void);

/* USART1/RS485 接收接口：数据由 RBNE 中断写入软件环形缓存。 */
void USART1_SendByte(uint8_t data);
void USART1_SendString(const char *string);
uint8_t USART1_ReadByte(uint8_t *data);
uint8_t USART1_RxOverflowed(void);
void USART1_RxClearOverflow(void);

/* USART0 TX DMA interfaces. */
uint8_t USART0_DMA_Send(const uint8_t *data, uint16_t length);
uint8_t USART0_DMA_IsBusy(void);
void USART0_DMA_Wait(void);

#endif /* __USART_H */

#ifndef __USART_H
#define __USART_H

#include "HeaderFiles.h"

#define USART0_BAUDRATE_DEFAULT 115200U

#define USART0_GPIO_PORT GPIOA
#define USART0_GPIO_AF   GPIO_AF_7
#define USART0_TX_PIN    GPIO_PIN_9
#define USART0_RX_PIN    GPIO_PIN_10
#define USART0_GPIO_PINS (USART0_TX_PIN | USART0_RX_PIN)

/* Initialize USART0: PA9 is TX, PA10 is RX, AF7, 8-N-1. */
void USART0_Init(uint32_t baudrate);

/* Polling transmit and non-blocking polling receive interfaces. */
void USART0_SendByte(uint8_t data);
void USART0_SendString(const char *string);
uint8_t USART0_ReadByte(uint8_t *data);

/* USART0 TX DMA interfaces. */
uint8_t USART0_DMA_Send(const uint8_t *data, uint16_t length);
uint8_t USART0_DMA_IsBusy(void);
void USART0_DMA_Wait(void);

#endif /* __USART_H */

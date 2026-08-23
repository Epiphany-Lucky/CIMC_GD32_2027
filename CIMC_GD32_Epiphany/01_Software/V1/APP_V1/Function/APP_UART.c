#include "APP_UART.h"

#include <stdio.h>
#include <string.h>

static char s_uart0_rx_buffer[APP_UART_RX_BUFFER_SIZE];
static char s_uart0_response[APP_UART_RX_BUFFER_SIZE + 20U];
static uint16_t s_uart0_rx_index;
static uint32_t s_uart0_rx_ticks;
static uint8_t s_uart0_rx_overflow;
static uint8_t s_uart0_discarding;

static void app_uart_store_byte(uint8_t data)
{
    /* 每收到一个字节都更新时间戳，超时任务据此判断一帧是否结束。 */
    s_uart0_rx_ticks = get_system_ms();

    if (s_uart0_discarding != 0U)
    {
        return;
    }

    if (s_uart0_rx_index >= (APP_UART_RX_BUFFER_SIZE - 1U))
    {
        s_uart0_rx_overflow = 1U;
        s_uart0_discarding = 1U;
        return;
    }

    s_uart0_rx_buffer[s_uart0_rx_index] = (char)data;
    s_uart0_rx_index++;
}

static void app_uart_clear_frame(void)
{
    memset(s_uart0_rx_buffer, 0, sizeof(s_uart0_rx_buffer));
    s_uart0_rx_index = 0U;
    s_uart0_rx_ticks = 0U;
    s_uart0_rx_overflow = 0U;
    s_uart0_discarding = 0U;
}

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

void Uart_Task(void)
{
    uint8_t data;
    uint32_t now_time;

    if (USART0_RxOverflowed() != 0U)
    {
        s_uart0_rx_overflow = 1U;
        USART0_RxClearOverflow();
    }

    while (USART0_ReadByte(&data) != 0U)
    {
        app_uart_store_byte(data);
    }

    if (s_uart0_rx_index == 0U)
    {
        return;
    }

    now_time = get_system_ms();
    if ((uint32_t)(now_time - s_uart0_rx_ticks) <= APP_UART_TIMEOUT_MS)
    {
        return;
    }

    if (s_uart0_rx_overflow != 0U)
    {
        (void)snprintf(s_uart0_response,
                       sizeof(s_uart0_response),
                       "uart rx overflow\n");
    }
    else
    {
        s_uart0_rx_buffer[s_uart0_rx_index] = '\0';
        (void)snprintf(s_uart0_response,
                       sizeof(s_uart0_response),
                       "uart data: %s\n",
                       s_uart0_rx_buffer);
    }

    /* 按课件的阻塞式串口发送方式回传，不依赖 TX DMA 完成标志。 */
    USART0_SendString(s_uart0_response);
    app_uart_clear_frame();
}

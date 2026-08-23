#include "APP_RS485.h"

#include <stdio.h>
#include <string.h>

static char s_rs485_rx_buffer[APP_RS485_RX_BUFFER_SIZE];
static char s_rs485_response[APP_RS485_RX_BUFFER_SIZE + 20U];
static uint16_t s_rs485_rx_index;
static uint32_t s_rs485_rx_ticks;
static uint8_t s_rs485_rx_overflow;
static uint8_t s_rs485_discarding;

static void app_rs485_discard_received_bytes(void)
{
    uint8_t data;

    /* MAX3485 的 RE# 接地，发送时本机也会收到自己的回波。 */
    while (USART1_ReadByte(&data) != 0U)
    {
    }
}

static void app_rs485_store_byte(uint8_t data)
{
    /* 每收到一个字节都更新时间戳，超时任务据此判断一帧是否结束。 */
    s_rs485_rx_ticks = get_system_ms();

    if (s_rs485_discarding != 0U)
    {
        return;
    }

    if (s_rs485_rx_index >= (APP_RS485_RX_BUFFER_SIZE - 1U))
    {
        s_rs485_rx_overflow = 1U;
        s_rs485_discarding = 1U;
        return;
    }

    s_rs485_rx_buffer[s_rs485_rx_index] = (char)data;
    s_rs485_rx_index++;
}

static void app_rs485_clear_frame(void)
{
    memset(s_rs485_rx_buffer, 0, sizeof(s_rs485_rx_buffer));
    s_rs485_rx_index = 0U;
    s_rs485_rx_ticks = 0U;
    s_rs485_rx_overflow = 0U;
    s_rs485_discarding = 0U;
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

    return USART1_DMA_Send((const uint8_t *)string, (uint16_t)length);
}

void RS485_Rx_Task(void)
{
    uint8_t data;
    uint32_t now_time;

    /*
     * RS485 是半双工总线。USART1 DMA 发送期间，收到的内容可能只是本机回波，
     * 不能把它继续拼成下一帧；真正的外部数据在发送结束后再接收。
     */
    if (USART1_DMA_IsBusy() != 0U)
    {
        app_rs485_discard_received_bytes();
        return;
    }

    if (USART1_RxOverflowed() != 0U)
    {
        s_rs485_rx_overflow = 1U;
        USART1_RxClearOverflow();
    }

    while (USART1_ReadByte(&data) != 0U)
    {
        app_rs485_store_byte(data);
    }

    if (s_rs485_rx_index == 0U)
    {
        return;
    }

    now_time = get_system_ms();
    if ((uint32_t)(now_time - s_rs485_rx_ticks) <= APP_RS485_TIMEOUT_MS)
    {
        return;
    }

    /*
     * USART1 既有周期性 DMA 发送，又有超时回传。
     * 回传必须等 DMA 完成后再切换 DE，否则两种发送方式会争用 USART1。
     * 当前帧先保留，下一次任务调度时继续重试，不能在这里清掉数据。
     */
    if (USART1_DMA_IsBusy() != 0U)
    {
        return;
    }

    if (s_rs485_rx_overflow != 0U)
    {
        (void)snprintf(s_rs485_response,
                       sizeof(s_rs485_response),
                       "uart rx overflow\n");
    }
    else
    {
        s_rs485_rx_buffer[s_rs485_rx_index] = '\0';
        (void)snprintf(s_rs485_response,
                       sizeof(s_rs485_response),
                       "uart data: %s\n",
                       s_rs485_rx_buffer);
    }

    /* 按课件的阻塞式串口发送方式回传，发送完成后再释放 DE。 */
    USART1_SendString(s_rs485_response);

    /* 丢弃本次发送期间由 MAX3485 接收端产生的本地回波。 */
    app_rs485_discard_received_bytes();
    app_rs485_clear_frame();
}

void RS485_Task(void)
{
    RS485_Printf("Hello world!");
}

#include "USART.h"

#define USART0_TX_DMA             DMA1
#define USART0_TX_DMA_CHANNEL     DMA_CH7
#define USART0_TX_DMA_SUBPERI     DMA_SUBPERI4

#define USART1_TX_DMA             DMA0
#define USART1_TX_DMA_CHANNEL     DMA_CH6
#define USART1_TX_DMA_SUBPERI     DMA_SUBPERI4

static volatile uint8_t s_usart0_dma_tx_busy;
static volatile uint8_t s_usart1_dma_tx_busy;

typedef struct
{
    volatile uint8_t data[USART_RX_BUFFER_SIZE];
    volatile uint16_t head;
    volatile uint16_t tail;
    volatile uint8_t overflow;
} USART_RX_BUFFER_T;

static USART_RX_BUFFER_T s_usart0_rx_buffer;
static USART_RX_BUFFER_T s_usart1_rx_buffer;

static void usart_rx_buffer_init(USART_RX_BUFFER_T *buffer)
{
    uint16_t index;

    if (buffer == 0)
    {
        return;
    }

    for (index = 0U; index < USART_RX_BUFFER_SIZE; index++)
    {
        buffer->data[index] = 0U;
    }

    buffer->head = 0U;
    buffer->tail = 0U;
    buffer->overflow = 0U;
}

static void usart_rx_buffer_push(USART_RX_BUFFER_T *buffer, uint8_t data)
{
    uint16_t next_head;

    if (buffer == 0)
    {
        return;
    }

    next_head = buffer->head + 1U;
    if (next_head >= USART_RX_BUFFER_SIZE)
    {
        next_head = 0U;
    }

    if (next_head == buffer->tail)
    {
        buffer->overflow = 1U;
        return;
    }

    buffer->data[buffer->head] = data;
    buffer->head = next_head;
}

static uint8_t usart_rx_buffer_pop(USART_RX_BUFFER_T *buffer, uint8_t *data)
{
    uint16_t next_tail;

    if ((buffer == 0) || (data == 0) || (buffer->head == buffer->tail))
    {
        return 0U;
    }

    *data = buffer->data[buffer->tail];
    next_tail = buffer->tail + 1U;
    if (next_tail >= USART_RX_BUFFER_SIZE)
    {
        next_tail = 0U;
    }

    buffer->tail = next_tail;
    return 1U;
}

static uint8_t usart_rx_buffer_overflowed(const USART_RX_BUFFER_T *buffer)
{
    if (buffer == 0)
    {
        return 0U;
    }

    return buffer->overflow;
}

static void usart_rx_buffer_clear_overflow(USART_RX_BUFFER_T *buffer)
{
    if (buffer != 0)
    {
        buffer->overflow = 0U;
    }
}

static void usart0_dma_clear_flags(void)
{
    dma_flag_clear(USART0_TX_DMA, USART0_TX_DMA_CHANNEL, DMA_FLAG_FEE);
    dma_flag_clear(USART0_TX_DMA, USART0_TX_DMA_CHANNEL, DMA_FLAG_SDE);
    dma_flag_clear(USART0_TX_DMA, USART0_TX_DMA_CHANNEL, DMA_FLAG_TAE);
    dma_flag_clear(USART0_TX_DMA, USART0_TX_DMA_CHANNEL, DMA_FLAG_HTF);
    dma_flag_clear(USART0_TX_DMA, USART0_TX_DMA_CHANNEL, DMA_FLAG_FTF);
}

static void usart0_dma_tx_finish(void)
{
    usart_dma_transmit_config(USART0, USART_TRANSMIT_DMA_DISABLE);
    dma_channel_disable(USART0_TX_DMA, USART0_TX_DMA_CHANNEL);
    usart0_dma_clear_flags();
    s_usart0_dma_tx_busy = 0U;
}

static void usart0_dma_tx_init(void)
{
    dma_single_data_parameter_struct dma_init_struct;

    rcu_periph_clock_enable(RCU_DMA1);

    dma_deinit(USART0_TX_DMA, USART0_TX_DMA_CHANNEL);
    dma_single_data_para_struct_init(&dma_init_struct);
    dma_init_struct.direction = DMA_MEMORY_TO_PERIPH;
    dma_init_struct.memory0_addr = 0U;
    dma_init_struct.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    dma_init_struct.number = 0U;
    dma_init_struct.periph_addr = (uint32_t)&USART_DATA(USART0);
    dma_init_struct.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    dma_init_struct.periph_memory_width = DMA_PERIPH_WIDTH_8BIT;
    dma_init_struct.circular_mode = DMA_CIRCULAR_MODE_DISABLE;
    dma_init_struct.priority = DMA_PRIORITY_HIGH;
    dma_single_data_mode_init(USART0_TX_DMA,
                              USART0_TX_DMA_CHANNEL,
                              &dma_init_struct);
    dma_channel_subperipheral_select(USART0_TX_DMA,
                                     USART0_TX_DMA_CHANNEL,
                                     USART0_TX_DMA_SUBPERI);
    dma_circulation_disable(USART0_TX_DMA, USART0_TX_DMA_CHANNEL);
    usart_dma_transmit_config(USART0, USART_TRANSMIT_DMA_DISABLE);
    dma_channel_disable(USART0_TX_DMA, USART0_TX_DMA_CHANNEL);
    usart0_dma_clear_flags();
    s_usart0_dma_tx_busy = 0U;
}

static void usart1_dma_clear_flags(void)
{
    dma_flag_clear(USART1_TX_DMA, USART1_TX_DMA_CHANNEL, DMA_FLAG_FEE);
    dma_flag_clear(USART1_TX_DMA, USART1_TX_DMA_CHANNEL, DMA_FLAG_SDE);
    dma_flag_clear(USART1_TX_DMA, USART1_TX_DMA_CHANNEL, DMA_FLAG_TAE);
    dma_flag_clear(USART1_TX_DMA, USART1_TX_DMA_CHANNEL, DMA_FLAG_HTF);
    dma_flag_clear(USART1_TX_DMA, USART1_TX_DMA_CHANNEL, DMA_FLAG_FTF);
}

static void usart1_dma_tx_finish(void)
{
    usart_dma_transmit_config(USART1, USART_TRANSMIT_DMA_DISABLE);
    dma_channel_disable(USART1_TX_DMA, USART1_TX_DMA_CHANNEL);
    usart1_dma_clear_flags();
    RS485_DE_SetReceive();
    s_usart1_dma_tx_busy = 0U;
}

static void usart1_dma_tx_init(void)
{
    dma_single_data_parameter_struct dma_init_struct;

    rcu_periph_clock_enable(RCU_DMA0);

    dma_deinit(USART1_TX_DMA, USART1_TX_DMA_CHANNEL);
    dma_single_data_para_struct_init(&dma_init_struct);
    dma_init_struct.direction = DMA_MEMORY_TO_PERIPH;
    dma_init_struct.memory0_addr = 0U;
    dma_init_struct.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    dma_init_struct.number = 0U;
    dma_init_struct.periph_addr = (uint32_t)&USART_DATA(USART1);
    dma_init_struct.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    dma_init_struct.periph_memory_width = DMA_PERIPH_WIDTH_8BIT;
    dma_init_struct.circular_mode = DMA_CIRCULAR_MODE_DISABLE;
    dma_init_struct.priority = DMA_PRIORITY_HIGH;
    dma_single_data_mode_init(USART1_TX_DMA,
                              USART1_TX_DMA_CHANNEL,
                              &dma_init_struct);
    dma_channel_subperipheral_select(USART1_TX_DMA,
                                     USART1_TX_DMA_CHANNEL,
                                     USART1_TX_DMA_SUBPERI);
    dma_circulation_disable(USART1_TX_DMA, USART1_TX_DMA_CHANNEL);
    usart_dma_transmit_config(USART1, USART_TRANSMIT_DMA_DISABLE);
    dma_channel_disable(USART1_TX_DMA, USART1_TX_DMA_CHANNEL);
    usart1_dma_clear_flags();
    RS485_DE_SetReceive();
    s_usart1_dma_tx_busy = 0U;
}

void USART0_Init(uint32_t baudrate)
{
    /* Enable GPIOA and USART0 clocks. */
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_USART0);

    /* PA9: USART0_TX, PA10: USART0_RX, both use AF7. */
    gpio_af_set(USART0_GPIO_PORT, USART0_GPIO_AF, USART0_GPIO_PINS);
    gpio_mode_set(USART0_GPIO_PORT,
                  GPIO_MODE_AF,
                  GPIO_PUPD_PULLUP,
                  USART0_GPIO_PINS);
    gpio_output_options_set(USART0_GPIO_PORT,
                            GPIO_OTYPE_PP,
                            GPIO_OSPEED_50MHZ,
                            USART0_GPIO_PINS);

    /* USART0: 8 data bits, no parity, 1 stop bit, no hardware flow control. */
    usart_deinit(USART0);
    usart_baudrate_set(USART0, baudrate);
    usart_word_length_set(USART0, USART_WL_8BIT);
    usart_stop_bit_set(USART0, USART_STB_1BIT);
    usart_parity_config(USART0, USART_PM_NONE);
    usart_hardware_flow_rts_config(USART0, USART_RTS_DISABLE);
    usart_hardware_flow_cts_config(USART0, USART_CTS_DISABLE);
    usart_receive_config(USART0, USART_RECEIVE_ENABLE);
    usart_transmit_config(USART0, USART_TRANSMIT_ENABLE);
    usart_enable(USART0);

    usart_rx_buffer_init(&s_usart0_rx_buffer);
    nvic_irq_enable(USART0_IRQn, 2U, 0U);
    usart_interrupt_enable(USART0, USART_INT_RBNE);
    usart0_dma_tx_init();
}

void RS485_DE_SetTransmit(void)
{
    gpio_bit_set(RS485_DE_PORT, RS485_DE_PIN);
}

void RS485_DE_SetReceive(void)
{
    gpio_bit_reset(RS485_DE_PORT, RS485_DE_PIN);
}

void USART1_Init(void)
{
    /* 开启 GPIOA 和 USART1 外设时钟。 */
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_USART1);

    /* PA1 作为 RS485 方向控制，低电平表示接收状态。 */
    gpio_mode_set(RS485_DE_PORT,
                  GPIO_MODE_OUTPUT,
                  GPIO_PUPD_NONE,
                  RS485_DE_PIN);
    gpio_output_options_set(RS485_DE_PORT,
                            GPIO_OTYPE_PP,
                            GPIO_OSPEED_50MHZ,
                            RS485_DE_PIN);
    RS485_DE_SetReceive();

    /* PA2 作为 USART1_TX，PA3 作为 USART1_RX，均使用 AF7 复用功能。 */
    gpio_af_set(USART1_GPIO_PORT, USART1_GPIO_AF, USART1_GPIO_PINS);
    gpio_mode_set(USART1_GPIO_PORT,
                  GPIO_MODE_AF,
                  GPIO_PUPD_PULLUP,
                  USART1_GPIO_PINS);
    gpio_output_options_set(USART1_GPIO_PORT,
                            GPIO_OTYPE_PP,
                            GPIO_OSPEED_50MHZ,
                            USART1_GPIO_PINS);

    /* USART1 配置为 8 位数据、无校验、1 位停止位，并关闭硬件流控。 */
    usart_deinit(USART1);
    usart_baudrate_set(USART1, USART1_BAUDRATE_DEFAULT);
    usart_word_length_set(USART1, USART_WL_8BIT);
    usart_stop_bit_set(USART1, USART_STB_1BIT);
    usart_parity_config(USART1, USART_PM_NONE);
    usart_hardware_flow_rts_config(USART1, USART_RTS_DISABLE);
    usart_hardware_flow_cts_config(USART1, USART_CTS_DISABLE);
    usart_receive_config(USART1, USART_RECEIVE_ENABLE);
    usart_transmit_config(USART1, USART_TRANSMIT_ENABLE);
    usart_enable(USART1);

    usart_rx_buffer_init(&s_usart1_rx_buffer);
    nvic_irq_enable(USART1_IRQn, 2U, 0U);
    usart_interrupt_enable(USART1, USART_INT_RBNE);
    usart1_dma_tx_init();
}

void USART0_SendByte(uint8_t data)
{
    usart_data_transmit(USART0, data);

    while (RESET == usart_flag_get(USART0, USART_FLAG_TBE))
    {
    }
}

void USART0_SendString(const char *string)
{
    if (string == 0)
    {
        return;
    }

    while (*string != '\0')
    {
        USART0_SendByte((uint8_t)*string);
        string++;
    }
}

void USART1_SendByte(uint8_t data)
{
    usart_data_transmit(USART1, data);

    while (RESET == usart_flag_get(USART1, USART_FLAG_TBE))
    {
    }
}

void USART1_SendString(const char *string)
{
    if (string == 0)
    {
        return;
    }

    /*
     * 轮询发送不能和 USART1 TX DMA 同时操作同一个 USART。
     * 这里不再死等 DMA；由上层任务先判断 DMA 是否空闲，
     * 这样即使 DMA 异常，也不会把整个 RS485 接收任务卡死。
     */
    if (USART1_DMA_IsBusy() != 0U)
    {
        return;
    }

    /* DMA 已经空闲，切换 DE 后再使用轮询方式发送。 */
    RS485_DE_SetTransmit();

    while (*string != '\0')
    {
        USART1_SendByte((uint8_t)*string);
        string++;
    }

    /* 最后一个字节必须真正移出移位寄存器后，才能释放 RS485 总线。 */
    while (RESET == usart_flag_get(USART1, USART_FLAG_TC))
    {
    }

    RS485_DE_SetReceive();
}

uint8_t USART0_ReadByte(uint8_t *data)
{
    return usart_rx_buffer_pop(&s_usart0_rx_buffer, data);
}

uint8_t USART0_RxOverflowed(void)
{
    return usart_rx_buffer_overflowed(&s_usart0_rx_buffer);
}

void USART0_RxClearOverflow(void)
{
    usart_rx_buffer_clear_overflow(&s_usart0_rx_buffer);
}

uint8_t USART1_ReadByte(uint8_t *data)
{
    return usart_rx_buffer_pop(&s_usart1_rx_buffer, data);
}

uint8_t USART1_RxOverflowed(void)
{
    return usart_rx_buffer_overflowed(&s_usart1_rx_buffer);
}

void USART1_RxClearOverflow(void)
{
    usart_rx_buffer_clear_overflow(&s_usart1_rx_buffer);
}

void USART0_IRQHandler(void)
{
    if (usart_interrupt_flag_get(USART0, USART_INT_FLAG_RBNE) != RESET)
    {
        usart_rx_buffer_push(&s_usart0_rx_buffer,
                             (uint8_t)usart_data_receive(USART0));
    }
}

void USART1_IRQHandler(void)
{
    if (usart_interrupt_flag_get(USART1, USART_INT_FLAG_RBNE) != RESET)
    {
        usart_rx_buffer_push(&s_usart1_rx_buffer,
                             (uint8_t)usart_data_receive(USART1));
    }
}

uint8_t USART0_DMA_Send(const uint8_t *data, uint16_t length)
{
    if ((data == 0) || (length == 0U))
    {
        return 0U;
    }

    if (USART0_DMA_IsBusy() != 0U)
    {
        return 0U;
    }

    dma_channel_disable(USART0_TX_DMA, USART0_TX_DMA_CHANNEL);
    usart_dma_transmit_config(USART0, USART_TRANSMIT_DMA_DISABLE);
    usart0_dma_clear_flags();
    dma_memory_address_config(USART0_TX_DMA,
                              USART0_TX_DMA_CHANNEL,
                              DMA_MEMORY_0,
                              (uint32_t)data);
    dma_transfer_number_config(USART0_TX_DMA,
                               USART0_TX_DMA_CHANNEL,
                               length);

    usart_flag_clear(USART0, USART_FLAG_TC);
    s_usart0_dma_tx_busy = 1U;
    usart_dma_transmit_config(USART0, USART_TRANSMIT_DMA_ENABLE);
    dma_channel_enable(USART0_TX_DMA, USART0_TX_DMA_CHANNEL);

    return 1U;
}

uint8_t USART0_DMA_IsBusy(void)
{
    if (s_usart0_dma_tx_busy == 0U)
    {
        return 0U;
    }

    if ((dma_flag_get(USART0_TX_DMA,
                      USART0_TX_DMA_CHANNEL,
                      DMA_FLAG_FEE) != RESET) ||
        (dma_flag_get(USART0_TX_DMA,
                      USART0_TX_DMA_CHANNEL,
                      DMA_FLAG_SDE) != RESET) ||
        (dma_flag_get(USART0_TX_DMA,
                      USART0_TX_DMA_CHANNEL,
                      DMA_FLAG_TAE) != RESET))
    {
        usart0_dma_tx_finish();
        return 0U;
    }

    if (dma_flag_get(USART0_TX_DMA,
                     USART0_TX_DMA_CHANNEL,
                     DMA_FLAG_FTF) == RESET)
    {
        return 1U;
    }

    if (usart_flag_get(USART0, USART_FLAG_TC) == RESET)
    {
        return 1U;
    }

    usart0_dma_tx_finish();
    return 0U;
}

void USART0_DMA_Wait(void)
{
    while (USART0_DMA_IsBusy() != 0U)
    {
    }
}

uint8_t USART1_DMA_Send(const uint8_t *data, uint16_t length)
{
    if ((data == 0) || (length == 0U))
    {
        return 0U;
    }

    if (USART1_DMA_IsBusy() != 0U)
    {
        return 0U;
    }

    dma_channel_disable(USART1_TX_DMA, USART1_TX_DMA_CHANNEL);
    usart_dma_transmit_config(USART1, USART_TRANSMIT_DMA_DISABLE);
    usart1_dma_clear_flags();
    dma_memory_address_config(USART1_TX_DMA,
                              USART1_TX_DMA_CHANNEL,
                              DMA_MEMORY_0,
                              (uint32_t)data);
    dma_transfer_number_config(USART1_TX_DMA,
                               USART1_TX_DMA_CHANNEL,
                               length);

    usart_flag_clear(USART1, USART_FLAG_TC);
    RS485_DE_SetTransmit();
    s_usart1_dma_tx_busy = 1U;
    usart_dma_transmit_config(USART1, USART_TRANSMIT_DMA_ENABLE);
    dma_channel_enable(USART1_TX_DMA, USART1_TX_DMA_CHANNEL);

    return 1U;
}

uint8_t USART1_DMA_IsBusy(void)
{
    if (s_usart1_dma_tx_busy == 0U)
    {
        return 0U;
    }

    if ((dma_flag_get(USART1_TX_DMA,
                      USART1_TX_DMA_CHANNEL,
                      DMA_FLAG_FEE) != RESET) ||
        (dma_flag_get(USART1_TX_DMA,
                      USART1_TX_DMA_CHANNEL,
                      DMA_FLAG_SDE) != RESET) ||
        (dma_flag_get(USART1_TX_DMA,
                      USART1_TX_DMA_CHANNEL,
                      DMA_FLAG_TAE) != RESET))
    {
        usart1_dma_tx_finish();
        return 0U;
    }

    if (dma_flag_get(USART1_TX_DMA,
                     USART1_TX_DMA_CHANNEL,
                     DMA_FLAG_FTF) == RESET)
    {
        return 1U;
    }

    if (usart_flag_get(USART1, USART_FLAG_TC) == RESET)
    {
        return 1U;
    }

    usart1_dma_tx_finish();
    return 0U;
}

void USART1_DMA_Wait(void)
{
    while (USART1_DMA_IsBusy() != 0U)
    {
    }
}

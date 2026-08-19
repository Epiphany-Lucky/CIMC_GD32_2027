#include <USART.h>

#define RS485_RX_BUF_SIZE      8192
#define RS485_BUFFER_SIZE      8192

static uint8_t rs485_dma_buf[RS485_RX_BUF_SIZE];
uint8_t        RS485_Buffer[RS485_BUFFER_SIZE];
__IO uint16_t  RS485_Len;
__IO uint8_t   RS485_Flag;

void USART1_Init(uint32_t baudrate)
{
    dma_single_data_parameter_struct dma_init_struct;

    RS485_Len  = 0;
    RS485_Flag = 0;

    /* --- 配置 DMA0 通道5：用于 USART1/RS485 接收 --- */
    rcu_periph_clock_enable(RCU_DMA0);

    dma_deinit(DMA0, DMA_CH5);
    dma_single_data_para_struct_init(&dma_init_struct);
    dma_init_struct.direction = DMA_PERIPH_TO_MEMORY;
    dma_init_struct.memory0_addr = (uint32_t)rs485_dma_buf;
    dma_init_struct.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    dma_init_struct.number = RS485_RX_BUF_SIZE;
    dma_init_struct.periph_addr = (uint32_t)(USART1 + 0x04U);
    dma_init_struct.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    dma_init_struct.periph_memory_width = DMA_PERIPH_WIDTH_8BIT;
    dma_init_struct.priority = DMA_PRIORITY_ULTRA_HIGH;
    dma_single_data_mode_init(DMA0, DMA_CH5, &dma_init_struct);

    dma_circulation_disable(DMA0, DMA_CH5);
    dma_channel_subperipheral_select(DMA0, DMA_CH5, DMA_SUBPERI4);
    dma_channel_enable(DMA0, DMA_CH5);

    /* --- 配置 GPIO：PA2发送，PA3接收，PA1控制RS485收发方向 --- */
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_USART1);

    gpio_af_set(GPIOA, GPIO_AF_7, GPIO_PIN_2 | GPIO_PIN_3);
    gpio_mode_set(GPIOA, GPIO_MODE_AF, GPIO_PUPD_PULLUP, GPIO_PIN_2);
    gpio_output_options_set(GPIOA, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_2);
    gpio_mode_set(GPIOA, GPIO_MODE_AF, GPIO_PUPD_PULLUP, GPIO_PIN_3);
    gpio_output_options_set(GPIOA, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_3);

    gpio_mode_set(RS485_DIR_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, RS485_DIR_PIN);
    gpio_output_options_set(RS485_DIR_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, RS485_DIR_PIN);
    gpio_bit_reset(RS485_DIR_PORT, RS485_DIR_PIN);

    /* --- 配置 USART1：8位数据、无校验、1位停止位，DMA接收，空闲中断判断一帧结束 --- */
    usart_deinit(USART1);
    usart_baudrate_set(USART1, baudrate);
    usart_word_length_set(USART1, USART_WL_8BIT);
    usart_stop_bit_set(USART1, USART_STB_1BIT);
    usart_parity_config(USART1, USART_PM_NONE);
    usart_hardware_flow_rts_config(USART1, USART_RTS_DISABLE);
    usart_hardware_flow_cts_config(USART1, USART_CTS_DISABLE);
    usart_receive_config(USART1, USART_RECEIVE_ENABLE);
    usart_transmit_config(USART1, USART_TRANSMIT_ENABLE);
    usart_dma_receive_config(USART1, USART_RECEIVE_DMA_ENABLE);
    usart_enable(USART1);

    nvic_irq_enable(USART1_IRQn, 1, 1);
    usart_interrupt_enable(USART1, USART_INT_IDLE);
}

void USART1_IRQHandler(void)
{
    if (usart_interrupt_flag_get(USART1, USART_INT_FLAG_IDLE) != RESET) {
        usart_interrupt_flag_clear(USART1, USART_INT_FLAG_IDLE);
        usart_data_receive(USART1);

        dma_channel_disable(DMA0, DMA_CH5);

        uint32_t remain = dma_transfer_number_get(DMA0, DMA_CH5);
        uint16_t len    = RS485_RX_BUF_SIZE - (uint16_t)remain;

        if (len > RS485_BUFFER_SIZE) len = RS485_BUFFER_SIZE;

        if (len > 0U) {
            for (uint16_t i = 0; i < len; i++) {
                RS485_Buffer[i] = rs485_dma_buf[i];
            }
            RS485_Len  = len;
            RS485_Flag = 1;
        }

        dma_flag_clear(DMA0, DMA_CH5, DMA_FLAG_FTF);
        dma_memory_address_config(DMA0, DMA_CH5, DMA_MEMORY_0, (uint32_t)rs485_dma_buf);
        dma_transfer_number_config(DMA0, DMA_CH5, RS485_RX_BUF_SIZE);
        dma_channel_enable(DMA0, DMA_CH5);
    }
}

int RS485_Printf(const char *format, ...)
{
    char buffer[256];
    va_list arg;
    int len;

    va_start(arg, format);
    len = vsnprintf(buffer, sizeof(buffer), format, arg);
    va_end(arg);

    if (len <= 0) {
        return len;
    }

    if (len >= (int)sizeof(buffer)) {
        len = sizeof(buffer) - 1;
    }

    usart_interrupt_disable(USART1, USART_INT_IDLE);
    usart_dma_receive_config(USART1, USART_RECEIVE_DMA_DISABLE);
    dma_channel_disable(DMA0, DMA_CH5);

    gpio_bit_set(RS485_DIR_PORT, RS485_DIR_PIN);
    delay_1ms(1);

    for (uint16_t i = 0; i < len; i++) {
        usart_data_transmit(USART1, (uint8_t)buffer[i]);
        while (RESET == usart_flag_get(USART1, USART_FLAG_TBE));
    }
    while (RESET == usart_flag_get(USART1, USART_FLAG_TC));

    delay_1ms(1);
    gpio_bit_reset(RS485_DIR_PORT, RS485_DIR_PIN);

    dma_flag_clear(DMA0, DMA_CH5, DMA_FLAG_FTF);
    dma_memory_address_config(DMA0, DMA_CH5, DMA_MEMORY_0, (uint32_t)rs485_dma_buf);
    dma_transfer_number_config(DMA0, DMA_CH5, RS485_RX_BUF_SIZE);
    dma_channel_enable(DMA0, DMA_CH5);
    usart_dma_receive_config(USART1, USART_RECEIVE_DMA_ENABLE);
    usart_interrupt_enable(USART1, USART_INT_IDLE);

    return len;
}


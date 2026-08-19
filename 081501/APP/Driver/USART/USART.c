#include <USART.h>

//USART0 串口0配置：APB2=120MHz，TX=PA9，RX=PA10，复用功能AF7
//接收使用 DMA1 通道5，子外设4
#define RX_BUF_SIZE   1024
#define FRAME_BUF_SIZE 768

static uint8_t  dma_buf[RX_BUF_SIZE];
uint8_t         frame_buf[FRAME_BUF_SIZE];
__IO uint16_t   rx_len;
__IO uint8_t    rx_flag;

void USART0_Init(uint32_t baudrate)
{
    dma_single_data_parameter_struct dma_init_struct;

    rx_len  = 0;
    rx_flag = 0;

    //配置 DMA1 通道5：用于 USART0 接收
    rcu_periph_clock_enable(RCU_DMA1);

    dma_deinit(DMA1, DMA_CH5);
    dma_single_data_para_struct_init(&dma_init_struct);
    dma_init_struct.direction = DMA_PERIPH_TO_MEMORY;
    dma_init_struct.memory0_addr = (uint32_t)dma_buf;
    dma_init_struct.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    dma_init_struct.number = RX_BUF_SIZE;
    dma_init_struct.periph_addr = (uint32_t)(USART0 + 0x04U);
    dma_init_struct.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    dma_init_struct.periph_memory_width = DMA_PERIPH_WIDTH_8BIT;
    dma_init_struct.priority = DMA_PRIORITY_ULTRA_HIGH;
    dma_single_data_mode_init(DMA1, DMA_CH5, &dma_init_struct);

    dma_circulation_disable(DMA1, DMA_CH5);
    dma_channel_subperipheral_select(DMA1, DMA_CH5, DMA_SUBPERI4);
    dma_channel_enable(DMA1, DMA_CH5);

    //配置 GPIO：PA9 为发送，PA10 为接收
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_USART0);

    gpio_af_set(GPIOA, GPIO_AF_7, GPIO_PIN_9 | GPIO_PIN_10);
    gpio_mode_set(GPIOA, GPIO_MODE_AF, GPIO_PUPD_PULLUP, GPIO_PIN_9);
    gpio_output_options_set(GPIOA, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_9);
    gpio_mode_set(GPIOA, GPIO_MODE_AF, GPIO_PUPD_PULLUP, GPIO_PIN_10);
    gpio_output_options_set(GPIOA, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_10);

    //配置 USART0：8位数据、无校验、1位停止位，DMA接收，空闲中断判断一帧结束
    usart_deinit(USART0);
    usart_baudrate_set(USART0, baudrate);
    usart_word_length_set(USART0, USART_WL_8BIT);
    usart_stop_bit_set(USART0, USART_STB_1BIT);
    usart_parity_config(USART0, USART_PM_NONE);
    usart_hardware_flow_rts_config(USART0, USART_RTS_DISABLE);
    usart_hardware_flow_cts_config(USART0, USART_CTS_DISABLE);
    usart_receive_config(USART0, USART_RECEIVE_ENABLE);
    usart_transmit_config(USART0, USART_TRANSMIT_ENABLE);
    usart_dma_receive_config(USART0, USART_RECEIVE_DMA_ENABLE);
    usart_enable(USART0);

    nvic_irq_enable(USART0_IRQn, 0, 0);
    usart_interrupt_enable(USART0, USART_INT_IDLE);
}

void USART0_IRQHandler(void)
{
    if (usart_interrupt_flag_get(USART0, USART_INT_FLAG_IDLE) != RESET) {
        usart_interrupt_flag_clear(USART0, USART_INT_FLAG_IDLE);
        usart_data_receive(USART0);  //读取数据寄存器，完成空闲中断清除流程

        uint32_t remain = dma_transfer_number_get(DMA1, DMA_CH5);
        uint16_t len    = RX_BUF_SIZE - (uint16_t)remain;

        //将 DMA 接收缓存复制到帧缓存
        if (len > FRAME_BUF_SIZE) len = FRAME_BUF_SIZE;
        for (uint16_t i = 0; i < len; i++) {
            frame_buf[i] = dma_buf[i];
        }
        rx_len  = len;
        rx_flag = 1;

        //重启 DMA：关闭通道->清除完成标志->重新配置->打开通道
        dma_channel_disable(DMA1, DMA_CH5);
        dma_flag_clear(DMA1, DMA_CH5, DMA_FLAG_FTF);
        dma_memory_address_config(DMA1, DMA_CH5, DMA_MEMORY_0, (uint32_t)dma_buf);
        dma_transfer_number_config(DMA1, DMA_CH5, RX_BUF_SIZE);
        dma_channel_enable(DMA1, DMA_CH5);
    }
}

int my_printf(uint32_t usart_periph, const char *format, ...)
{
    char buffer[256];
    va_list arg;
    int len;

    va_start(arg, format);
    len = vsnprintf(buffer, sizeof(buffer), format, arg);
    va_end(arg);

    for (uint16_t i = 0; i < len; i++) {
        usart_data_transmit(usart_periph, (uint8_t)buffer[i]);
        while (RESET == usart_flag_get(usart_periph, USART_FLAG_TBE));
    }

    return len;
}




#define RS485_RX_BUF_SIZE      512
#define RS485_BUFFER_SIZE      256

static uint8_t rs485_dma_buf[RS485_RX_BUF_SIZE];
uint8_t        RS485_Buffer[RS485_BUFFER_SIZE];
__IO uint16_t  RS485_Len;
__IO uint8_t   RS485_Flag;
static uint16_t rs485_pending_len;
static uint32_t rs485_t35_us;
static uint8_t rs485_overflow;

static void rs485_dma_restart(void)
{
    dma_flag_clear(DMA0, DMA_CH5, DMA_FLAG_FTF);
    dma_memory_address_config(DMA0, DMA_CH5, DMA_MEMORY_0,
                              (uint32_t)rs485_dma_buf);
    dma_transfer_number_config(DMA0, DMA_CH5, RS485_RX_BUF_SIZE);
    dma_channel_enable(DMA0, DMA_CH5);
}

static void rs485_receive_state_clear(void)
{
    timer_disable(TIMER6);
    timer_interrupt_flag_clear(TIMER6, TIMER_INT_FLAG_UP);
    rs485_pending_len = 0U;
    rs485_overflow = 0U;
}

void USART1_Init(uint32_t baudrate, uint8_t data_bits, uint8_t stop_bits, uint8_t parity)
{
    dma_single_data_parameter_struct dma_init_struct;
    timer_parameter_struct timer_init_struct;
    uint32_t bits_per_char;

    RS485_Len = 0U;
    RS485_Flag = 0U;
    rs485_pending_len = 0U;
    rs485_overflow = 0U;

    if (baudrate == 0U)
    {
        baudrate = 9600U;
    }
    if (baudrate > 19200U)
    {
        rs485_t35_us = 1750U;
    }
    else
    {
        bits_per_char = 1U + (data_bits == 0U ? 7U : 8U) + (stop_bits == 2U ? 2U : 1U) + (parity == 0U ? 0U : 1U);
        rs485_t35_us = (3500000U * bits_per_char + baudrate - 1U) / baudrate;
    }

    //配置 DMA0 通道5：用于 USART1/RS485 接收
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

    //配置 GPIO：PA2发送，PA3接收，PA1控制RS485收发方向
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

    //按决赛通讯寄存器重配数据位、停止位和校验
    usart_deinit(USART1);
    usart_baudrate_set(USART1, baudrate);
    usart_word_length_set(USART1, (data_bits != 0U && parity != 0U) ? USART_WL_9BIT : USART_WL_8BIT);
    usart_stop_bit_set(USART1, stop_bits == 2U ? USART_STB_2BIT : USART_STB_1BIT);
    if (parity == 1U) usart_parity_config(USART1, USART_PM_ODD);
    else if (parity == 2U) usart_parity_config(USART1, USART_PM_EVEN);
    else usart_parity_config(USART1, USART_PM_NONE);
    usart_hardware_flow_rts_config(USART1, USART_RTS_DISABLE);
    usart_hardware_flow_cts_config(USART1, USART_CTS_DISABLE);
    usart_receive_config(USART1, USART_RECEIVE_ENABLE);
    usart_transmit_config(USART1, USART_TRANSMIT_ENABLE);
    usart_dma_receive_config(USART1, USART_RECEIVE_DMA_ENABLE);
    usart_enable(USART1);

    nvic_irq_enable(USART1_IRQn, 1, 1);
    usart_interrupt_enable(USART1, USART_INT_IDLE);

    /* TIMER6 counts in microseconds and publishes a frame after T3.5. */
    rcu_periph_clock_enable(RCU_TIMER6);
    timer_deinit(TIMER6);
    timer_struct_para_init(&timer_init_struct);
    timer_init_struct.prescaler = 119U;
    timer_init_struct.alignedmode = TIMER_COUNTER_EDGE;
    timer_init_struct.counterdirection = TIMER_COUNTER_UP;
    timer_init_struct.period = rs485_t35_us - 1U;
    timer_init_struct.clockdivision = TIMER_CKDIV_DIV1;
    timer_init_struct.repetitioncounter = 0U;
    timer_init(TIMER6, &timer_init_struct);
    timer_interrupt_enable(TIMER6, TIMER_INT_UP);
    nvic_irq_enable(TIMER6_IRQn, 1U, 2U);
}

void USART1_IRQHandler(void)
{
    uint32_t remain;
    uint16_t len;
    uint16_t copy_len;
    uint16_t i;

    if (usart_interrupt_flag_get(USART1, USART_INT_FLAG_IDLE) != RESET)
    {
        usart_interrupt_flag_clear(USART1, USART_INT_FLAG_IDLE);
        usart_data_receive(USART1);

        timer_disable(TIMER6);
        timer_interrupt_flag_clear(TIMER6, TIMER_INT_FLAG_UP);
        dma_channel_disable(DMA0, DMA_CH5);

        remain = dma_transfer_number_get(DMA0, DMA_CH5);
        len = RS485_RX_BUF_SIZE - (uint16_t)remain;

        if ((len > 0U) && (RS485_Flag == 0U))
        {
            copy_len = len;
            if (copy_len > (RS485_BUFFER_SIZE - rs485_pending_len))
            {
                copy_len = RS485_BUFFER_SIZE - rs485_pending_len;
                rs485_overflow = 1U;
            }

            for (i = 0U; i < copy_len; i++)
            {
                RS485_Buffer[rs485_pending_len + i] = rs485_dma_buf[i];
            }
            rs485_pending_len += copy_len;
            if (copy_len < len)
            {
                rs485_overflow = 1U;
            }
        }

        rs485_dma_restart();

        if ((rs485_pending_len > 0U) || (rs485_overflow != 0U))
        {
            timer_autoreload_value_config(TIMER6, rs485_t35_us - 1U);
            timer_counter_value_config(TIMER6, 0U);
            timer_interrupt_flag_clear(TIMER6, TIMER_INT_FLAG_UP);
            timer_enable(TIMER6);
        }
    }
}

void TIMER6_IRQHandler(void)
{
    if (timer_interrupt_flag_get(TIMER6, TIMER_INT_FLAG_UP) != RESET)
    {
        timer_interrupt_flag_clear(TIMER6, TIMER_INT_FLAG_UP);
        timer_disable(TIMER6);

        if ((rs485_pending_len > 0U) &&
            (rs485_overflow == 0U) &&
            (RS485_Flag == 0U))
        {
            RS485_Len = rs485_pending_len;
            RS485_Flag = 1U;
        }
        rs485_pending_len = 0U;
        rs485_overflow = 0U;
    }
}

int RS485_SendBytes(const uint8_t *data, uint16_t length)
{
    uint16_t i;

    if ((data == NULL) || (length == 0U))
    {
        return 0;
    }

    usart_interrupt_disable(USART1, USART_INT_IDLE);
    usart_dma_receive_config(USART1, USART_RECEIVE_DMA_DISABLE);
    dma_channel_disable(DMA0, DMA_CH5);
    rs485_receive_state_clear();

    gpio_bit_set(RS485_DIR_PORT, RS485_DIR_PIN);
    delay_1ms(1U);

    for (i = 0U; i < length; i++)
    {
        usart_data_transmit(USART1, data[i]);
        while (RESET == usart_flag_get(USART1, USART_FLAG_TBE))
        {
        }
    }
    while (RESET == usart_flag_get(USART1, USART_FLAG_TC))
    {
    }

    delay_1ms(1U);
    gpio_bit_reset(RS485_DIR_PORT, RS485_DIR_PIN);

    rs485_dma_restart();
    usart_dma_receive_config(USART1, USART_RECEIVE_DMA_ENABLE);
    usart_interrupt_enable(USART1, USART_INT_IDLE);

    return (int)length;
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

    return RS485_SendBytes((const uint8_t *)buffer, (uint16_t)len);
}


#include <APP_Usart.h>


uint16_t USART0_ReadFrame(uint8_t *out_buf, uint16_t max_len)//读出固件数据流
{
    uint16_t len;
    uint16_t i;

    if (out_buf == 0)
		{
        return 0;
    }

    if (!rx_flag) 
		{
        return 0;
    }

    __disable_irq();

    len = rx_len;

    if (len > max_len) 
		{
        len = max_len;
    }

    for (i = 0; i < len; i++)
		{
        out_buf[i] = frame_buf[i];
    }

    rx_len = 0;
    rx_flag = 0;

    __enable_irq();

    return len;
}

void USART0_WaitTransmitDone(void)//等待一帧数据发完
{
    while (RESET == usart_flag_get(USART0, USART_FLAG_TC))
		{
    }
}
//串口回显：收到什么，就原样发送回去
//void uart_task(void)
//{
//    uint16_t len;

//    if (!rx_flag) return;

//    len     = rx_len;
//    rx_flag = 0;

//    for (uint16_t i = 0; i < len; i++) {
//        usart_data_transmit(USART0, frame_buf[i]);
//        while (RESET == usart_flag_get(USART0, USART_FLAG_TBE));
//    }
//}


//RS485
//RS485收到什么，就通过RS485原样发送回去
void RS485_Task(void)
{
	
    uint16_t len;

    if (!RS485_Flag) return;

    len = RS485_Len;
    RS485_Flag = 0;

    gpio_bit_set(RS485_DIR_PORT, RS485_DIR_PIN);
    delay_1ms(1);

    for (uint16_t i = 0; i < len; i++) 
	  {
        usart_data_transmit(USART1, RS485_Buffer[i]);
        while (RESET == usart_flag_get(USART1, USART_FLAG_TBE));
    }
    while (RESET == usart_flag_get(USART1, USART_FLAG_TC));

    delay_1ms(1);
    gpio_bit_reset(RS485_DIR_PORT, RS485_DIR_PIN);
}

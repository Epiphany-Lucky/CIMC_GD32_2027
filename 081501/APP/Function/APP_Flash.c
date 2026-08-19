#include "APP_Flash.h"

void Flash_Task(void)
{
		Read_Flash(0x1234, 5);
		my_printf(USART0, "exti_Flash= %s\r\n", flash_buffer);
		Write_Flash(0x1234,"ooooo");
	
	
}

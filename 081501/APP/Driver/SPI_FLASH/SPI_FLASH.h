#ifndef __SPI_FLASH_H
#define __SPI_FLASH_H


#include "HeaderFiles.h"

#define  SPI_FLASH_PAGE_SIZE           256      /* SPI Flash 页大小：256 字节 */
#define  SPI_FLASH_SECTOR_SIZE         4096     /* SPI Flash 扇区大小：4096 字节，即 4KB */
#define  SPI_FLASH_BUFFER_SIZE         4096     /* 读写封装使用的共享缓冲区大小 */

/* 拉低片选信号，选中 SPI Flash */
#define  SPI_FLASH_CS_LOW()            gpio_bit_reset(GPIOB, GPIO_PIN_12)

/* 拉高片选信号，取消选中 SPI Flash */
#define  SPI_FLASH_CS_HIGH()           gpio_bit_set(GPIOB, GPIO_PIN_12)

extern uint8_t  flash_buffer[SPI_FLASH_BUFFER_SIZE];
extern uint32_t flash_buffer_len;


/* 初始化 SPI Flash 使用的 GPIO 引脚和 SPI 外设参数 */
void spi_flash_init(void);

/* 擦除指定地址所在的 Flash 扇区 */
void spi_flash_sector_erase(uint32_t sector_addr);

/* 擦除整片 Flash */
void spi_flash_bulk_erase(void);

/* 向 Flash 的一页内写入多个字节 */
void spi_flash_page_write(uint8_t* pbuffer, uint32_t write_addr, uint16_t num_byte_to_write);

/* 向 Flash 写入一块连续数据，可自动按页拆分写入 */
void spi_flash_buffer_write(uint8_t* pbuffer, uint32_t write_addr, uint32_t num_byte_to_write);

/* 从 Flash 读取一块连续数据 */
void spi_flash_buffer_read(uint8_t* pbuffer, uint32_t read_addr, uint16_t num_byte_to_read);

/* 读取 Flash 芯片 ID */
uint32_t spi_flash_read_id(void);

/* 启动一次从 Flash 指定地址开始的连续读取序列 */
void spi_flash_start_read_sequence(uint32_t read_addr);

/* 从 SPI Flash 读取 1 个字节 */
uint8_t spi_flash_read_byte(void);

/* 通过 SPI 发送 1 个字节，并返回同时接收到的 1 个字节 */
uint8_t spi_flash_send_byte(uint8_t byte);

/* 通过 SPI 发送 1 个半字，即 16 位数据，并返回同时接收到的 16 位数据 */
uint16_t spi_flash_send_halfword(uint16_t half_word);

/* 使能 Flash 写入权限，写入或擦除前必须先调用 */
void spi_flash_write_enable(void);

/* 轮询 Flash 状态寄存器中的 WIP 位，等待写入或擦除操作结束 */
void spi_flash_wait_for_write_end(void);

/* 擦除指定地址开始的一段 Flash 区域，可保护未覆盖完整扇区的数据 */
void spi_flash_buffer_erase(uint32_t sector_addr, uint32_t num_byte_to_erase);

/* 读取指定地址的数据到共享缓冲区 flash_buffer */
void Read_Flash(uint32_t addr, uint16_t num_byte_to_read);

/* 按 printf 风格格式化后写入 Flash */
void Write_Flash(uint32_t addr, const char *format, ...);

				    
#endif



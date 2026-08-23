#ifndef __FLASH_H
#define __FLASH_H

#include "gd32f4xx.h"
#include "gd32f4xx_libopt.h"
#include <stdint.h>

/* GD25Q40E 的硬件连接：SPI1 + PB12 片选。 */
#define FLASH_SPI_PERIPH       SPI1
#define FLASH_CS_PORT          GPIOB
#define FLASH_CS_PIN           GPIO_PIN_12
#define FLASH_SPI_PORT         GPIOB
#define FLASH_SPI_PINS         (GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15)
#define FLASH_SPI_AF           GPIO_AF_5

/* GD25Q40E 的存储组织参数。 */
#define FLASH_CAPACITY_BYTES   (512U * 1024U)
#define FLASH_PAGE_SIZE        256U
#define FLASH_SECTOR_SIZE      4096U

/* Flash 命令。 */
#define FLASH_CMD_WRITE_ENABLE 0x06U
#define FLASH_CMD_READ_STATUS  0x05U
#define FLASH_CMD_READ_DATA    0x03U
#define FLASH_CMD_PAGE_PROGRAM 0x02U
#define FLASH_CMD_SECTOR_ERASE 0x20U
#define FLASH_CMD_READ_ID      0x9FU

/* 状态寄存器位。 */
#define FLASH_STATUS_WIP       0x01U
#define FLASH_STATUS_WEL       0x02U

typedef enum
{
    FLASH_STATUS_OK = 0U,
    FLASH_STATUS_ERROR,
    FLASH_STATUS_TIMEOUT,
    FLASH_STATUS_INVALID_PARAM
} FLASH_Status;

#define FLASH_CS_LOW()  gpio_bit_reset(FLASH_CS_PORT, FLASH_CS_PIN)
#define FLASH_CS_HIGH() gpio_bit_set(FLASH_CS_PORT, FLASH_CS_PIN)

void FLASH_Init(void);
uint32_t FLASH_ReadID(void);
uint8_t FLASH_ReadStatus(void);
FLASH_Status FLASH_EraseSector(uint32_t address);
FLASH_Status FLASH_PageProgram(uint32_t address,
                               const uint8_t *data,
                               uint16_t length);
FLASH_Status FLASH_Read(uint32_t address, uint8_t *data, uint32_t length);

#endif /* __FLASH_H */

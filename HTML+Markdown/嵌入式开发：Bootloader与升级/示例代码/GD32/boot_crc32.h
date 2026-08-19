#ifndef BOOT_CRC32_H
#define BOOT_CRC32_H

#include <stdint.h>

#define BOOT_CRC32_INIT  0xFFFFFFFFUL
#define BOOT_CRC16_INIT  0xFFFFU

uint32_t Boot_Crc32Update(uint32_t crc,
                          const uint8_t *data,
                          uint32_t size);
uint32_t Boot_Crc32Final(uint32_t crc);
uint32_t Boot_Crc32Calc(const uint8_t *data, uint32_t size);
uint16_t Boot_Crc16Update(uint16_t crc,
                          const uint8_t *data,
                          uint32_t size);
uint16_t Boot_Crc16Calc(const uint8_t *data, uint32_t size);

#endif

#ifndef BOOT_FLASH_H
#define BOOT_FLASH_H

#include "HeaderFiles.h"

bool Boot_FlashErase(uint32_t start_addr, uint32_t size);//擦除
bool Boot_FlashWrite(uint32_t start_addr, const uint8_t *data, uint32_t size);//写入

#endif



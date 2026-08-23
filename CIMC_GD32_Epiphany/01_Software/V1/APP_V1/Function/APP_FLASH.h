#ifndef __APP_FLASH_H
#define __APP_FLASH_H

#include "FLASH.h"

FLASH_Status APP_FLASH_Write(uint32_t address,
                             const uint8_t *data,
                             uint32_t length);

#endif /* __APP_FLASH_H */

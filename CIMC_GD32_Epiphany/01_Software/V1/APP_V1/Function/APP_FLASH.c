#include "APP_FLASH.h"

FLASH_Status APP_FLASH_Write(uint32_t address,
                             const uint8_t *data,
                             uint32_t length)
{
    FLASH_Status status;
    uint32_t page_offset;
    uint32_t page_length;

    if ((data == 0U) || (length == 0U))
    {
        return FLASH_STATUS_INVALID_PARAM;
    }

    if ((address >= FLASH_CAPACITY_BYTES) ||
        (length > (FLASH_CAPACITY_BYTES - address)))
    {
        return FLASH_STATUS_INVALID_PARAM;
    }

    while (length > 0U)
    {
        page_offset = address & (FLASH_PAGE_SIZE - 1U);
        page_length = FLASH_PAGE_SIZE - page_offset;
        if (page_length > length)
        {
            page_length = length;
        }

        status = FLASH_PageProgram(address, data, (uint16_t)page_length);
        if (status != FLASH_STATUS_OK)
        {
            return status;
        }

        address += page_length;
        data += page_length;
        length -= page_length;
    }

    return FLASH_STATUS_OK;
}

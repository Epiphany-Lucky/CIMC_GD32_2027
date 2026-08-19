#include "boot_crc32.h"

/*
 * 放置位置：081501/APP/Protocol/Bootloader/boot_crc32.c
 * 或：081501/Bootloader/Protocol/Bootloader/boot_crc32.c
 * 两端必须使用完全相同的初值、移位方向、多项式和数据范围。
 */

uint32_t Boot_Crc32Update(uint32_t crc,
                          const uint8_t *data,
                          uint32_t size)
{
    uint32_t i;
    uint32_t bit;

    if (data == 0)
        return crc;

    for (i = 0U; i < size; i++)
    {
        crc ^= data[i];
        for (bit = 0U; bit < 8U; bit++)
        {
            if ((crc & 1U) != 0U)
                crc = (crc >> 1) ^ 0xEDB88320UL;
            else
                crc >>= 1;
        }
    }

    return crc;
}

uint32_t Boot_Crc32Final(uint32_t crc)
{
    return crc ^ 0xFFFFFFFFUL;
}

uint32_t Boot_Crc32Calc(const uint8_t *data, uint32_t size)
{
    if (data == 0)
        return 0U;

    return Boot_Crc32Final(
        Boot_Crc32Update(BOOT_CRC32_INIT, data, size));
}

uint16_t Boot_Crc16Update(uint16_t crc,
                          const uint8_t *data,
                          uint32_t size)
{
    uint32_t i;
    uint8_t bit;

    if (data == 0)
        return crc;

    for (i = 0U; i < size; i++)
    {
        crc ^= data[i];
        for (bit = 0U; bit < 8U; bit++)
        {
            if ((crc & 0x0001U) != 0U)
                crc = (uint16_t)((crc >> 1) ^ 0xA001U);
            else
                crc >>= 1;
        }
    }

    return crc;
}

uint16_t Boot_Crc16Calc(const uint8_t *data, uint32_t size)
{
    return Boot_Crc16Update(BOOT_CRC16_INIT, data, size);
}

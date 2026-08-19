#include "boot_crc32.h"
//crc32用于判断参数 bootloader
uint32_t Boot_Crc32Update(uint32_t crc, const uint8_t *data, uint32_t size)
{
    uint32_t i;
    uint32_t bit;

    for (i = 0; i < size; i++)
	{
        crc ^= data[i];

        for (bit = 0; bit < 8; bit++) 
		   {
            if (crc & 1) 
						{
                crc = (crc >> 1) ^ 0xEDB88320UL;
            } else 
						{
                crc = crc >> 1;
            }
        }
    }

    return crc;
}

uint32_t Boot_Crc32Final(uint32_t crc)
{
    return crc ^ 0xFFFFFFFFUL;
}

//最后返回CRC的计算值
uint32_t Boot_Crc32Calc(const uint8_t *data, uint32_t size)
{
    return Boot_Crc32Final(Boot_Crc32Update(BOOT_CRC32_INIT, data, size));
}



//解析数据帧crc16
uint16_t Boot_Crc16Update(uint16_t crc, const uint8_t *data, uint32_t size)
{
    uint32_t i;
    uint8_t bit;

    for (i = 0; i < size; i++)
    {
        crc ^= data[i];

        for (bit = 0; bit < 8; bit++)
        {
            if ((crc & 0x0001) != 0)
            {
                crc = (crc >> 1) ^ 0xA001;
            }
            else
            {
                crc >>= 1;
            }
        }
    }

    return crc;
}
//返回数据
uint16_t Boot_Crc16Calc(const uint8_t *data, uint32_t size)
{
    return Boot_Crc16Update(BOOT_CRC16_INIT, data, size);
}


#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/*
 * PC 端验证示例：
 * - CRC32：验证固件整体内容；
 * - CRC16：验证通信帧内容；
 * - 魔数、长度和 CRC：验证升级包是否可以进入安装阶段；
 * - Flash 地址范围：验证擦写请求不会越过芯片边界。
 *
 * 这个文件不访问 GD32 FMC、NVIC 或真实 Flash，
 * 因此可在电脑上直接编译。真实擦写仍必须在 Bootloader 工程中验证。
 */

#define BL_FLASH_BASE_ADDR       0x08000000UL
#define BL_FLASH_END_ADDR        0x0807FFFFUL
#define BL_APP_SIZE              0x00020000UL
#define BL_PACKAGE_MAGIC_SIZE    4U
#define BL_PACKAGE_MAGIC_BYTE0   0x5AU
#define BL_PACKAGE_MAGIC_BYTE1   0xA5U
#define BL_PACKAGE_MAGIC_BYTE2   0xC3U
#define BL_PACKAGE_MAGIC_BYTE3   0x3CU
#define BOOT_CRC32_INIT          0xFFFFFFFFUL
#define BOOT_CRC16_INIT          0xFFFFU

static uint32_t Boot_Crc32Update(uint32_t crc,
                                  const uint8_t *data,
                                  uint32_t size)
{
    uint32_t i;
    uint32_t bit;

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

static uint32_t Boot_Crc32Final(uint32_t crc)
{
    return crc ^ 0xFFFFFFFFUL;
}

static uint32_t Boot_Crc32Calc(const uint8_t *data, uint32_t size)
{
    return Boot_Crc32Final(
        Boot_Crc32Update(BOOT_CRC32_INIT, data, size));
}

static uint16_t Boot_Crc16Calc(const uint8_t *data, uint32_t size)
{
    uint32_t i;
    uint8_t bit;
    uint16_t crc = BOOT_CRC16_INIT;

    for (i = 0U; i < size; i++)
    {
        crc ^= data[i];
        for (bit = 0U; bit < 8U; bit++)
        {
            if ((crc & 1U) != 0U)
                crc = (uint16_t)((crc >> 1) ^ 0xA001U);
            else
                crc >>= 1;
        }
    }

    return crc;
}

static bool Boot_FlashIsRangeValid(uint32_t start_addr,
                                   uint32_t size)
{
    if (size == 0U ||
        start_addr < BL_FLASH_BASE_ADDR ||
        start_addr > BL_FLASH_END_ADDR)
        return false;

    /* 用减法比较避免 start_addr + size 溢出。 */
    return size <= (BL_FLASH_END_ADDR - start_addr + 1UL);
}

static bool Boot_BufOk(const uint8_t *package, uint32_t package_size)
{
    if (package == NULL || package_size <= BL_PACKAGE_MAGIC_SIZE)
        return false;

    return package[0] == BL_PACKAGE_MAGIC_BYTE0 &&
           package[1] == BL_PACKAGE_MAGIC_BYTE1 &&
           package[2] == BL_PACKAGE_MAGIC_BYTE2 &&
           package[3] == BL_PACKAGE_MAGIC_BYTE3;
}

static bool Boot_AppPackageIsValid(const uint8_t *package,
                                   uint32_t package_size,
                                   uint32_t expected_app_crc32)
{
    uint32_t app_size;

    if (!Boot_BufOk(package, package_size))
        return false;

    app_size = package_size - BL_PACKAGE_MAGIC_SIZE;
    if (app_size == 0U || app_size > BL_APP_SIZE)
        return false;

    return Boot_Crc32Calc(&package[BL_PACKAGE_MAGIC_SIZE], app_size) ==
           expected_app_crc32;
}

int main(void)
{
    uint8_t package[12] = {
        BL_PACKAGE_MAGIC_BYTE0,
        BL_PACKAGE_MAGIC_BYTE1,
        BL_PACKAGE_MAGIC_BYTE2,
        BL_PACKAGE_MAGIC_BYTE3,
        0x10U, 0x20U, 0x30U, 0x40U,
        0x50U, 0x60U, 0x70U, 0x80U
    };
    uint32_t app_crc32;
    uint16_t frame_crc16;

    app_crc32 = Boot_Crc32Calc(&package[BL_PACKAGE_MAGIC_SIZE], 8U);
    frame_crc16 = Boot_Crc16Calc(package, sizeof(package));
    printf("APP CRC32 = 0x%08lX\n", (unsigned long)app_crc32);
    printf("Frame CRC16 = 0x%04X\n", frame_crc16);

    assert(Boot_FlashIsRangeValid(BL_FLASH_BASE_ADDR, 4U));
    assert(Boot_FlashIsRangeValid(BL_FLASH_END_ADDR - 3U, 4U));
    assert(!Boot_FlashIsRangeValid(BL_FLASH_END_ADDR, 2U));
    printf("[PASS] Flash address range checks\n");

    assert(Boot_BufOk(package, sizeof(package)));
    assert(Boot_AppPackageIsValid(package, sizeof(package), app_crc32));
    printf("[PASS] magic, length and APP CRC checks\n");

    package[0] = 0x00U;
    assert(!Boot_BufOk(package, sizeof(package)));
    package[0] = BL_PACKAGE_MAGIC_BYTE0;
    package[5] ^= 0x01U;
    assert(!Boot_AppPackageIsValid(package, sizeof(package), app_crc32));
    printf("[PASS] corrupted package is rejected\n");

    puts("BOOTLOADER LOGIC DEMO: PASS");
    return 0;
}

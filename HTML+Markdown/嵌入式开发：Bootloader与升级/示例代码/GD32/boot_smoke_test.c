#include "HeaderFiles.h"

/*
 * GD32 Bootloader 实机冒烟测试。
 * 放置位置：081501/Bootloader/Function/boot_smoke_test.c
 * 在 main.c 的 Boot_Task() 之前调用 Boot_SmokeTest()。
 * 结果从 USART1/RS485 输出，硬件连接见课程中的原理图映射。
 *
 * 这个测试不擦除 APP、BACKUP 或 STAGING，适合首次下载后确认：
 * 1. CRC 文件已经加入工程；
 * 2. BootParam_t 可以读取；
 * 3. Bootloader 能够识别当前 APP 向量表；
 * 4. USART1/RS485 发送路径可用。
 */
void Boot_SmokeTest(void)
{
    static const uint8_t test_data[] =
        {0x47U, 0x44U, 0x33U, 0x32U, 0x2DU, 0x42U, 0x4CU};
    BootParam_t parameter;
    uint32_t crc32;

    crc32 = Boot_Crc32Calc(test_data, sizeof(test_data));

    if (!Boot_ParamLoad(&parameter))
    {
        RS485_Printf("BOOT SMOKE: parameter invalid\r\n");
        Boot_ParamSetDefault(&parameter);
    }

    RS485_Printf("BOOT SMOKE: crc32=0x%08X\r\n",
                 (unsigned int)crc32);
    RS485_Printf("BOOT SMOKE: baud=%lu app_size=%lu\r\n",
                 (unsigned long)parameter.baudrate,
                 (unsigned long)parameter.app_size);

    if (Boot_AppIsValid())
        RS485_Printf("BOOT SMOKE: APP vector valid\r\n");
    else
        RS485_Printf("BOOT SMOKE: APP vector invalid\r\n");
}

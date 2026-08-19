#include "HeaderFiles.h"

int main(void)
{
    System_Init();
    OLED_Clear();
    oled_printf(0, 0, "%s", TEAM_ID);
    oled_printf(0, 1, "Bootloader");
    Boot_Rollback_Process(); // 在原升级状态机之前处理0x9999手动回滚请求
    Boot_Task();

    while (1)
    {
        UsrFunction();
    }
}

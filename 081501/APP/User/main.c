#include "APP_Task.h"
#include "HeaderFiles.h"

int main(void)
{
    uint16_t key_event;
    SCB->VTOR = BL_APP_START_ADDR;
    System_Init();

    OLED_Clear();
    oled_printf(0, 0, "%s", TEAM_ID);
    oled_printf(0, 1, "%s", "IDLE      ");

    /* 系统初始化完成后立即发送一次上电心跳报文。 */
    if (bw_Reply(bw_device_id,
                 BW_TYPE_HEARTBEAT,
                 BW_COMMAND_HEARTBEAT,
                 0,
                 0U))
    {
        bw_reply_back();
        bw_heartbeat_sent = 1U;
    }

    while (1)
    {
        led_disp(ucLed);
        UsrFunction();

        if (Key_Value != 0U)
        {
            key_event = Key_Value;
            Key_Value = 0U;
            if (key_event == 1U)
            {
                oled_printf(0, 1, "%s", "FACTORY   ");
            }
            else if (key_event == 2U)
            {
                oled_printf(0, 1, "%s", "NORMAL    ");
            }
            else if (key_event == 3U)
            {
                if (APP_TF_SaveConfig() == APP_TF_OK) RS485_Printf("TF SAVE OK\r\n");
                else RS485_Printf("TF SAVE ERROR\r\n");
            }
        }
    }
}

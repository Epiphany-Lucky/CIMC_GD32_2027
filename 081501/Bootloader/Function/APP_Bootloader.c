#include "APP_Bootloader.h"

// ȫ�����������ṹ�壺�洢����״̬���豸ID�������ʡ�������Ϣ��CRC�������ȣ����籣�棩
static BootParam_t g_boot_param;

//ͨ��ָ��
#define CMD_0502       0x0502  //��λ���·��̼����ݰ���֪ͨ Boot ��ʼ���� BIN �ļ�
#define CMD_0503       0x0503  //��λ��֪ͨ Boot ִ�а�װ�̼�����¼ APP��

//��������״̬��
#define UP_OFF         0       // �ر���������
#define UP_WAIT        1       // �ȴ���λ��ָ�10s����ʱ����ʱֱ����APP��
#define UP_BIN         2       // ���ڽ���BIN�̼�������
#define UP_READY       3       // �̼�����������ϣ��ȴ�CMD_0503��װ

#define BIN_BUF_SIZE   8192    // �̼����ջ�������С 8KB
#define BIN_START_MS   10000   // �հ���ʱ����ʱ��û�յ������ж�ʧ��
#define BIN_END_MS     800     // �հ�������Ĭ�ȴ���800ms����������Ϊ�������

static uint8_t up_sta = UP_OFF;// ������״̬
static uint8_t wait_app;       // ��־���Ƿ���������ʱ��ʱ��תAPP��
static uint8_t msg_10;
static uint8_t msg_7;
static uint8_t msg_4;
static uint8_t msg_1;          // ����ʱ��ӡ���ظ���־������ѭ��ˢ����

static uint32_t up_t0;         // ����ȴ�״̬��ʼʱ���
static uint32_t bin_t;         // ���һ���յ��̼����ݵ�ʱ����������жϳ�ʱ��
static uint32_t pkg_len;       // ��ǰ�ѽ��չ̼��ֽڳ���
static uint16_t up_id;         // ��ǰͨ��Ŀ���豸ID
static uint8_t rx_buf[BIN_BUF_SIZE];    // ���ڵ��ν�����ʱ����
static uint8_t pkg_buf[BIN_BUF_SIZE];   // �����̼������ջ���

BootParam_t *Boot_GetParam(void)        // ����ӿڣ��������������ṹ��ָ�룬�ⲿ�ɶ�ȡ/�޸���������
{
    return &g_boot_param;
}

void Boot_Task(void)
{
    

    if (!Boot_ParamLoad(&g_boot_param))
    {
        Boot_ParamSave(&g_boot_param);
    }

    USART1_Init(g_boot_param.baudrate);

    if (g_boot_param.update_state != BOOT_UPDATE_REQUESTED)
    {
        delay_1ms(BL_NORMAL_WAIT_MS);

        if (Boot_AppIsValid())
        {
            Boot_JumpToApp();
        }

        g_boot_param.last_error = BOOT_ERROR_APP_INVALID;
        Boot_ParamSave(&g_boot_param);

        while (1)
        {
        }
    }
    up_sta = UP_WAIT;
    wait_app = 1;
    up_t0 = get_system_ms();
    bin_t = up_t0;
    pkg_len = 0;
    up_id = (uint16_t)g_boot_param.device_id;

    msg_10 = 0;
    msg_7 = 0;
    msg_4 = 0;
    msg_1 = 0;

    RS485_Printf("using command to interrupt start Application\r\n");
    RS485_Printf("wait for start Application (10s)......\r\n");
    msg_10 = 1;

    ask_sta = ASK_IDLE;
    RS485_Flag = 0;
    RS485_Len = 0;


}
static void Boot_GoApp(void)
{
    g_boot_param.update_state = BOOT_UPDATE_IDLE;
    Boot_ParamSave(&g_boot_param);

    if (Boot_AppIsValid())
    {
        Boot_JumpToApp();
    }

    g_boot_param.last_error = BOOT_ERROR_APP_INVALID;
    Boot_ParamSave(&g_boot_param);

    while (1)
    {
    }
}

static void Boot_Show(void)
{
    uint32_t dt;

    dt = get_system_ms() - up_t0;

    if (dt < 3000UL)
    {
        if (msg_10 == 0)
        {
            msg_10 = 1;
            RS485_Printf("wait for start Application (10s)......\r\n");
        }
    }
    else if (dt < 6000UL)
    {
        if (msg_7 == 0)
        {
            msg_7 = 1;
            RS485_Printf("wait for start Application (7s)......\r\n");
        }
    }
    else if (dt < 9000)
    {
        if (msg_4 == 0)
        {
            msg_4 = 1;
            RS485_Printf("wait for start Application (4s)......\r\n");
        }
    }
    else
    {
        if (msg_1 == 0)
        {
            msg_1 = 1;
            RS485_Printf("wait for start Application (1s)......\r\n");
        }
    }
}

static bool Boot_PkgOk(void)
{
    const uint8_t *p;

    if (pkg_len <= BL_PACKAGE_MAGIC_SIZE)
    {
        return false;
    }

    p = (const uint8_t *)BL_STAGING_START_ADDR;

    if (p[0] != BL_PACKAGE_MAGIC_BYTE0) return false;
    if (p[1] != BL_PACKAGE_MAGIC_BYTE1) return false;
    if (p[2] != BL_PACKAGE_MAGIC_BYTE2) return false;
    if (p[3] != BL_PACKAGE_MAGIC_BYTE3) return false;

    return true;
}

static bool Boot_BufOk(void)
{
    if (pkg_len <= BL_PACKAGE_MAGIC_SIZE) return false;
    if (pkg_buf[0] != BL_PACKAGE_MAGIC_BYTE0) return false;
    if (pkg_buf[1] != BL_PACKAGE_MAGIC_BYTE1) return false;
    if (pkg_buf[2] != BL_PACKAGE_MAGIC_BYTE2) return false;
    if (pkg_buf[3] != BL_PACKAGE_MAGIC_BYTE3) return false;
    return true;
}

static void Boot_Ok(uint16_t id, uint16_t cmd)
{
    Ask_Ok(id, cmd);
    Send_Ask((uint16_t)g_boot_param.device_id);
}

static void Boot_Err(uint16_t id, uint16_t cmd)
{
    Ask_Reply(id, ASK_TYPE_ERR, cmd, 0, 0);
    Send_Ask((uint16_t)g_boot_param.device_id);
}

static void Boot_BinInit(void)
{
    pkg_len = 0;
    bin_t = get_system_ms();
    RS485_Flag = 0;
    RS485_Len = 0;
}

static bool Boot_RxCopy(uint16_t *len)
{
    uint16_t i;
    uint16_t n;

    if (RS485_Flag == 0)
    {
        return false;
    }

    __disable_irq();

    n = RS485_Len;
    if (n > BIN_BUF_SIZE)
    {
        n = BIN_BUF_SIZE;
    }

    for (i = 0; i < n; i++)
    {
        rx_buf[i] = RS485_Buffer[i];
    }

    RS485_Flag = 0;
    RS485_Len = 0;

    __enable_irq();

    *len = n;
    return n > 0;
}

static void Boot_RxBin(void)
{
    uint16_t len;
    uint16_t i;
    uint32_t now;
    uint32_t erase_len;

    now = get_system_ms();

    if (Boot_RxCopy(&len))
    {
        if ((pkg_len + len) > BIN_BUF_SIZE)
        {
            g_boot_param.last_error = BOOT_ERROR_RECEIVE_FAILED;
            g_boot_param.fail_count++;
            Boot_ParamSave(&g_boot_param);
            Boot_Err(up_id, CMD_0502);
            up_sta = UP_WAIT;
            wait_app = 0;
            return;
        }

        for (i = 0; i < len; i++)
        {
            pkg_buf[pkg_len + i] = rx_buf[i];
        }

        pkg_len += len;
        bin_t = now;
        return;
    }

    if (pkg_len == 0)
    {
        if ((uint32_t)(now - bin_t) >= BIN_START_MS)
        {
            g_boot_param.last_error = BOOT_ERROR_RECEIVE_FAILED;
            g_boot_param.fail_count++;
            Boot_ParamSave(&g_boot_param);
            Boot_Err(up_id, CMD_0502);
            up_sta = UP_WAIT;
            wait_app = 0;
        }

        return;
    }

    if ((uint32_t)(now - bin_t) < BIN_END_MS)
    {
        return;
    }

    if (Boot_BufOk())
    {
        erase_len = ((pkg_len + BL_FLASH_PAGE_SIZE - 1) / BL_FLASH_PAGE_SIZE) * BL_FLASH_PAGE_SIZE;

        if (!Boot_FlashErase(BL_STAGING_START_ADDR, erase_len) || !Boot_FlashWrite(BL_STAGING_START_ADDR, pkg_buf, pkg_len))
        {
            g_boot_param.last_error = BOOT_ERROR_RECEIVE_FAILED;
            g_boot_param.fail_count++;
            Boot_ParamSave(&g_boot_param);
            Boot_Err(up_id, CMD_0502);
            up_sta = UP_WAIT;
            wait_app = 0;
            return;
        }

        g_boot_param.update_state = BOOT_UPDATE_PACKAGE_READY;
        g_boot_param.package_size = pkg_len;
        g_boot_param.package_crc32 = Boot_Crc32Calc(pkg_buf, pkg_len);
        Boot_ParamSave(&g_boot_param);
        Boot_Ok(up_id, CMD_0502);
        up_sta = UP_READY;
    }
    else
    {
        g_boot_param.update_state = BOOT_UPDATE_REQUESTED;
        g_boot_param.last_error = BOOT_ERROR_PACKAGE_INVALID;
        g_boot_param.fail_count++;
        Boot_ParamSave(&g_boot_param);
        Boot_Err(up_id, CMD_0502);
        up_sta = UP_WAIT;
        wait_app = 0;
    }
}

static bool Boot_Install(void)
{
    uint32_t app_len;
    const uint8_t *app;

    if (!Boot_PkgOk())
    {
        g_boot_param.last_error = BOOT_ERROR_PACKAGE_INVALID;
        return false;
    }

    app_len = pkg_len - BL_PACKAGE_MAGIC_SIZE;
    if (app_len == 0 || app_len > BL_APP_SIZE)
    {
        g_boot_param.last_error = BOOT_ERROR_PACKAGE_INVALID;
        return false;
    }

    app = (const uint8_t *)(BL_STAGING_START_ADDR + BL_PACKAGE_MAGIC_SIZE);

    if (!Boot_Rollback_BackupCurrent())
    {
        g_boot_param.last_error = BOOT_ERROR_COPY_FAILED;
        return false;
    }

    g_boot_param.update_state = BOOT_UPDATE_INSTALLING;
    Boot_ParamSave(&g_boot_param);

    if (!Boot_FlashErase(BL_APP_START_ADDR, BL_APP_SIZE))
    {
        g_boot_param.last_error = BOOT_ERROR_COPY_FAILED;
        return false;
    }

    if (!Boot_FlashWrite(BL_APP_START_ADDR, app, app_len))
    {
        g_boot_param.last_error = BOOT_ERROR_COPY_FAILED;
        return false;
    }

    g_boot_param.update_state = BOOT_UPDATE_IDLE;
    g_boot_param.package_size = pkg_len;
    g_boot_param.package_crc32 = Boot_Crc32Calc((const uint8_t *)BL_STAGING_START_ADDR, pkg_len);
    g_boot_param.app_size = app_len;
    g_boot_param.app_crc32 = Boot_Crc32Calc((const uint8_t *)BL_APP_START_ADDR, app_len);
    g_boot_param.update_count++;
    g_boot_param.last_error = BOOT_ERROR_NONE;
    Boot_ParamSave(&g_boot_param);

    return Boot_AppIsValid();
}

void Boot_Update(void)
{
    uint16_t id;
    uint16_t cmd;
    uint8_t type;

    if (up_sta == UP_OFF)
    {
        return;
    }

    if (up_sta == UP_BIN)
    {
        Boot_RxBin();
        return;
    }

    if (up_sta == UP_WAIT && wait_app == 1)
    {
        Boot_Show();

        if ((uint32_t)(get_system_ms() - up_t0) >= BL_UPDATE_WAIT_MS)
        {
            Boot_GoApp();
        }
    }

    Send_Ask((uint16_t)g_boot_param.device_id);

    if (ask_sta != ASK_PARSE)
    {
        return;
    }

    id = ask_rx.id;
    cmd = ask_rx.cmd;
    type = ask_rx.type;
    ask_sta = ASK_IDLE;

    if (id == ASK_ID_ALL)
    {
        id = (uint16_t)g_boot_param.device_id;
    }

    if (type != ASK_TYPE_CMD)
    {
        Boot_Err(id, cmd);
        return;
    }

    if (cmd == CMD_0502)
    {
        up_id = id;
        wait_app = 0;

        Boot_BinInit();
        up_sta = UP_BIN;
        return;
    }
    if (cmd == CMD_0503)
    {
        if (up_sta != UP_READY)
        {
            Boot_Err(id, CMD_0503);
            return;
        }

        Boot_Ok(id, CMD_0503);
        delay_1ms(5);

        if (Boot_Install())
        {
            NVIC_SystemReset();
        }

        g_boot_param.update_state = BOOT_UPDATE_FAILED;
        g_boot_param.fail_count++;
        Boot_ParamSave(&g_boot_param);
        up_sta = UP_WAIT;
        wait_app = 0;
        return;
    }

    Boot_Err(id, cmd);
}

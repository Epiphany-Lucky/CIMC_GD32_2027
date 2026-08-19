//完成参数页的读写
#include "boot_param.h"


static uint32_t Boot_ParamCalcCrc(const BootParam_t *param)//计算参数结构体的 CRC32 校验值
{
    return Boot_Crc32Calc((const uint8_t *)param, (uint32_t)offsetof(BootParam_t, param_crc32));
}

//判断波特率是否合法，只能是4种约定的波特率
static bool Boot_IsBaudrateValid(uint32_t baudrate)
{
    return baudrate == 4800UL || baudrate == 9600UL || baudrate == 19200UL || baudrate == 115200UL;
}

//检查从Flash读取的参数是否合法 
static bool Boot_ParamIsValid(const BootParam_t *param)
{
    if (param == NULL)
    {
        return false;
    }



    if (param->version != BOOT_PARAM_VERSION)
    {
        return false;
    }

    if (param->update_state > BOOT_UPDATE_FAILED)
    {
        return false;
    }

    //设备ID范围是否合法
    if (param->device_id == 0U || param->device_id >= 0xFFFFU)
    {
        return false;
    }

    if (!Boot_IsBaudrateValid(param->baudrate))
    {
        return false;
    }

    
    if (param->app_run_addr != BL_APP_START_ADDR || param->app_backup_addr != BL_BACKUP_START_ADDR || param->package_addr != BL_STAGING_START_ADDR)
    {
        return false;
    }

 
    if (param->package_size > BL_STAGING_SIZE || param->app_size > BL_APP_SIZE)
    {
        return false;
    }

    if (param->huigun_flag > BOOT_HUIGUN_REQUEST)
    {
        return false;
    }

    if (Boot_ParamCalcCrc(param) != param->param_crc32)
    {
        return false;
    }

    return true;
}

//初始化参数页
void Boot_ParamSetDefault(BootParam_t *param)
{
    if (param == NULL)
    {
        return;
    }

    memset(param, 0, sizeof(BootParam_t));


    param->version = BOOT_PARAM_VERSION;

    param->update_state = BOOT_UPDATE_IDLE;

    param->device_id = BOOT_DEFAULT_DEVICE_ID;
    param->baudrate = BOOT_DEFAULT_BAUDRATE;

    param->app_run_addr = BL_APP_START_ADDR;
    param->app_backup_addr = BL_BACKUP_START_ADDR;
    param->package_addr = BL_STAGING_START_ADDR;

    param->last_error = BOOT_ERROR_NONE;
    param->huigun_flag = BOOT_HUIGUN_CLEAR;

    param->param_crc32 = Boot_ParamCalcCrc(param);
}

//从参数区读取参数 
bool Boot_ParamLoad(BootParam_t *param)
{
    BootParam_t stored_param;

    if (param == NULL)
    {
        return false;
    }

    memcpy(&stored_param, (const void *)BL_PARAM_START_ADDR, sizeof(BootParam_t));

    if (!Boot_ParamIsValid(&stored_param))
    {
        Boot_ParamSetDefault(param);
        return false;
    }

    *param = stored_param;

    return true;
}

//保存参数页
bool Boot_ParamSave(const BootParam_t *param)
{
    BootParam_t write_param;
    static uint8_t page_cache[BL_PARAM_SIZE];

    if (param == NULL)
    {
        return false;
    }

    memcpy(page_cache, (const void *)BL_PARAM_START_ADDR, BL_PARAM_SIZE);

    write_param = *param;

    write_param.version = BOOT_PARAM_VERSION;
    write_param.param_crc32 = Boot_ParamCalcCrc(&write_param);

    memcpy(page_cache, &write_param, sizeof(BootParam_t));

    if (!Boot_FlashErase(BL_PARAM_START_ADDR, BL_PARAM_SIZE))
    {
        return false;
    }

    if (!Boot_FlashWrite(BL_PARAM_START_ADDR, page_cache, BL_PARAM_SIZE))
    {
        return false;
    }

    return true;
}

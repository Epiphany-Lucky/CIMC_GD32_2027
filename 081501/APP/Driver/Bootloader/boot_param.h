#ifndef BOOT_PARAM_H
#define BOOT_PARAM_H

#include "HeaderFiles.h"

#define BOOT_PARAM_VERSION          3U

//固件升级状态 
#define BOOT_UPDATE_IDLE            0U
#define BOOT_UPDATE_REQUESTED       1U
#define BOOT_UPDATE_PACKAGE_READY   2U
#define BOOT_UPDATE_INSTALLING      3U
#define BOOT_UPDATE_FAILED          4U

//Bootloader错误码 
#define BOOT_ERROR_NONE             0U
#define BOOT_ERROR_PARAM_INVALID    1U
#define BOOT_ERROR_PACKAGE_INVALID  2U
#define BOOT_ERROR_RECEIVE_FAILED   3U
#define BOOT_ERROR_COPY_FAILED      4U
#define BOOT_ERROR_APP_INVALID      5U

#define BOOT_DEFAULT_DEVICE_ID      0x0001U
#define BOOT_DEFAULT_BAUDRATE       19200UL

#define BOOT_HUIGUN_CLEAR           0U //没有手动回滚请求
#define BOOT_HUIGUN_REQUEST         1U //APP请求Bootloader恢复备份固件

typedef struct
{
    uint32_t version;
    uint32_t update_state;

    uint32_t device_id;
    uint32_t baudrate;

    uint32_t package_size;
    uint32_t package_crc32;

    uint32_t app_size;
    uint32_t app_crc32;

    uint32_t app_run_addr;
    uint32_t app_backup_addr;
    uint32_t package_addr;

    uint32_t update_count;
    uint32_t fail_count;
    uint32_t last_error;
    uint32_t huigun_flag;
    uint32_t param_crc32;
} BootParam_t;

bool Boot_ParamLoad(BootParam_t *param);
bool Boot_ParamSave(const BootParam_t *param);
void Boot_ParamSetDefault(BootParam_t *param);

#endif

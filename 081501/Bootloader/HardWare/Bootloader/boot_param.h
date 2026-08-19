#ifndef BOOT_PARAM_H
#define BOOT_PARAM_H

#include "HeaderFiles.h"

#define BOOT_PARAM_VERSION          3U

//固件升级状态 
#define BOOT_UPDATE_IDLE            0    //当前没有升级任务
#define BOOT_UPDATE_REQUESTED       1    //已经请求进入升级模式
#define BOOT_UPDATE_PACKAGE_READY   2    //新固件包已经接收完成
#define BOOT_UPDATE_INSTALLING      3    //正在把新固件安装到 APP 区
#define BOOT_UPDATE_FAILED          4    //升级失败

//Bootloader错误码 
#define BOOT_ERROR_NONE             0
#define BOOT_ERROR_PARAM_INVALID    1
#define BOOT_ERROR_PACKAGE_INVALID  2
#define BOOT_ERROR_RECEIVE_FAILED   3
#define BOOT_ERROR_COPY_FAILED      4
#define BOOT_ERROR_APP_INVALID      5

#define BOOT_DEFAULT_DEVICE_ID      0x0001U
#define BOOT_DEFAULT_BAUDRATE       19200UL    //波特率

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

    uint32_t app_run_addr;         //APP运行区起始地址
    uint32_t app_backup_addr;      //APP备份区起始地址
    uint32_t package_addr;         //升级包暂存区起始地址

    uint32_t update_count;
    uint32_t fail_count;
    uint32_t last_error;
    uint32_t huigun_flag;
    uint32_t param_crc32;          //整个参数结构体自己的 CRC32 校验值
} BootParam_t;

bool Boot_ParamLoad(BootParam_t *param);
bool Boot_ParamSave(const BootParam_t *param);
void Boot_ParamSetDefault(BootParam_t *param);

#endif

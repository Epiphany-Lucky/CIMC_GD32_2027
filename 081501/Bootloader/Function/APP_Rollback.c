#include "APP_Bootloader.h"

#define BOOT_ROLLBACK_META_ADDRESS (BL_PARAM_START_ADDR + 0x100UL) // 备份元数据在Boot参数页中的固定位置
#define BOOT_ROLLBACK_META_OFFSET 0x100UL                          // 备份元数据相对Boot参数页的偏移
#define BOOT_ROLLBACK_META_MAGIC 0x42575031UL                      // BWP1，判断备份元数据是否有效

typedef struct
{
    uint32_t magic;      // 固定为BOOT_ROLLBACK_META_MAGIC
    uint32_t size;       // 备份固件实际字节数
    uint32_t crc32;      // 备份固件CRC32
    uint32_t meta_crc32; // 本结构体前三个字段的CRC32
} BootRollbackMeta_t;    // 手动回滚使用的备份固件元数据

static uint32_t Boot_RollbackMetaCrc(const BootRollbackMeta_t *meta) // 计算备份元数据CRC32
{
    return Boot_Crc32Calc((const uint8_t *)meta, (uint32_t)offsetof(BootRollbackMeta_t, meta_crc32));
}

static bool Boot_RollbackMetaLoad(BootRollbackMeta_t *meta) // 读取并校验备份长度、CRC和元数据CRC
{
    if (meta == NULL)
        return false;
    memcpy(meta, (const void *)BOOT_ROLLBACK_META_ADDRESS, sizeof(*meta));
    if (meta->magic != BOOT_ROLLBACK_META_MAGIC || meta->size == 0U || meta->size > BL_BACKUP_SIZE)
        return false;
    return meta->meta_crc32 == Boot_RollbackMetaCrc(meta);
}

static bool Boot_RollbackMetaSave(uint32_t size, uint32_t crc32) // 保存元数据且不破坏同一Flash页中的Boot参数
{
    static uint8_t page_cache[BL_PARAM_SIZE];
    BootRollbackMeta_t meta;

    if (size == 0U || size > BL_BACKUP_SIZE)
        return false;
    memcpy(page_cache, (const void *)BL_PARAM_START_ADDR, BL_PARAM_SIZE);
    meta.magic = BOOT_ROLLBACK_META_MAGIC;
    meta.size = size;
    meta.crc32 = crc32;
    meta.meta_crc32 = Boot_RollbackMetaCrc(&meta);
    memcpy(&page_cache[BOOT_ROLLBACK_META_OFFSET], &meta, sizeof(meta));
    if (!Boot_FlashErase(BL_PARAM_START_ADDR, BL_PARAM_SIZE))
        return false;
    return Boot_FlashWrite(BL_PARAM_START_ADDR, page_cache, BL_PARAM_SIZE);
}

static bool Boot_RollbackBackupCurrentApp(BootParam_t *parameter) // 把当前有效APP复制到备份区
{
    uint32_t size;
    uint32_t crc32;

    if (parameter == NULL || !Boot_AppIsValid())
        return false;
    size = parameter->app_size;
    if (size == 0U || size > BL_APP_SIZE || Boot_Crc32Calc((const uint8_t *)BL_APP_START_ADDR, size) != parameter->app_crc32)
        size = BL_APP_SIZE;
    crc32 = Boot_Crc32Calc((const uint8_t *)BL_APP_START_ADDR, size);
    if (!Boot_FlashErase(BL_BACKUP_START_ADDR, BL_BACKUP_SIZE))
        return false;
    if (!Boot_FlashWrite(BL_BACKUP_START_ADDR, (const uint8_t *)BL_APP_START_ADDR, size))
        return false;
    if (Boot_Crc32Calc((const uint8_t *)BL_BACKUP_START_ADDR, size) != crc32)
        return false;
    return Boot_RollbackMetaSave(size, crc32);
}

static void Boot_RollbackRestore(BootParam_t *parameter) // 恢复备份固件并在写后重新校验CRC
{
    BootRollbackMeta_t meta;

    if (parameter == NULL)
        return;
    if (!Boot_RollbackMetaLoad(&meta) || Boot_Crc32Calc((const uint8_t *)BL_BACKUP_START_ADDR, meta.size) != meta.crc32)
    {
        parameter->huigun_flag = BOOT_HUIGUN_CLEAR;
        parameter->update_state = BOOT_UPDATE_FAILED;
        parameter->last_error = BOOT_ERROR_APP_INVALID;
        parameter->fail_count++;
        Boot_ParamSave(parameter);
        return;
    }

    if (!Boot_FlashErase(BL_APP_START_ADDR, BL_APP_SIZE) || !Boot_FlashWrite(BL_APP_START_ADDR, (const uint8_t *)BL_BACKUP_START_ADDR, meta.size) || Boot_Crc32Calc((const uint8_t *)BL_APP_START_ADDR, meta.size) != meta.crc32)
    {
        parameter->huigun_flag = BOOT_HUIGUN_CLEAR;
        parameter->update_state = BOOT_UPDATE_FAILED;
        parameter->last_error = BOOT_ERROR_COPY_FAILED;
        parameter->fail_count++;
        Boot_ParamSave(parameter);
        return;
    }

    parameter->huigun_flag = BOOT_HUIGUN_CLEAR;
    parameter->update_state = BOOT_UPDATE_IDLE;
    parameter->app_size = meta.size;
    parameter->app_crc32 = meta.crc32;
    parameter->last_error = BOOT_ERROR_NONE;
    if (Boot_ParamSave(parameter))
        NVIC_SystemReset();
}

void Boot_Rollback_Process(void) // 系统启动时优先处理APP写入的手动回滚请求
{
    BootParam_t parameter;

    if (!Boot_ParamLoad(&parameter))
        Boot_ParamSave(&parameter);
    if (parameter.huigun_flag == BOOT_HUIGUN_REQUEST)
    {
        Boot_RollbackRestore(&parameter);
    }
}

bool Boot_Rollback_BackupCurrent(void) // 升级安装前保存当前固件，保证备份代表升级前版本
{
    BootParam_t parameter;

    if (!Boot_ParamLoad(&parameter))
        return false;
    return Boot_RollbackBackupCurrentApp(&parameter);
}

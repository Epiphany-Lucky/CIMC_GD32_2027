#ifndef __TF_H
#define __TF_H

#include <stdint.h>

/* 本模块对外提供的所有 SD 地址均为字节地址。 */
#define TF_SD_BLOCK_SIZE          512UL
#define TF_ID_INVALID             0xFFFFU

/* GD25Q40E 外部 SPI Flash 中专用于设备 ID 的 4 KiB 扇区。 */
#define TF_FLASH_ID_ADDRESS       0x00001000UL

typedef enum
{
    TF_OK = 0,
    TF_ERROR_PARAM,
    TF_ERROR_NOT_READY,
    TF_ERROR_TIMEOUT,
    TF_ERROR_RESPONSE,
    TF_ERROR_DATA,
    TF_ERROR_LAYOUT,
    TF_ERROR_VERIFY,
    TF_ERROR_FS,
    TF_ERROR_FULL,
    TF_ERROR_NAME,
    TF_ERROR_STATE,
    TF_ERROR_UNSUPPORTED,
    TF_ERROR_NOT_FOUND,
    TF_ERROR_FORMAT,
    TF_ERROR_OVERFLOW
} TF_Error_t;

#define TF_MAX_STREAMS            8U
#define TF_MAX_PATH_LENGTH        128U

typedef struct
{
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
} TF_Time_t;

typedef enum
{
    TF_NAME_FIXED = 0,
    TF_NAME_DATETIME,
    TF_NAME_SEQUENCE,
    TF_NAME_BOOT_ID,
    TF_NAME_CUSTOM
} TF_NameMode_t;

typedef enum
{
    TF_FULL_CONTINUE = 0,
    TF_FULL_STOP,
    TF_FULL_DELETE_OLDEST
} TF_FullPolicy_t;

/* 自定义命名函数只负责生成文件名，不包含目录路径。
 * 成功返回 1；生成的文件名必须包含扩展名。 */
typedef uint8_t (*TF_CustomNameFn)(char *name,
                                   uint16_t name_size,
                                   uint32_t sequence,
                                   const TF_Time_t *time);

/* 字符串和回调函数在文件引擎运行期间必须始终有效。
 * max_records == 0：不按记录条数换文件。
 * max_files == 0：不限制目录内文件数量。
 * sync_every == 0：仅在换文件、手动刷新或关闭时同步。
 * sequence_seed：顺序编号或上电编号的起始值。 */
typedef struct
{
    uint8_t enabled;
    const char *directory;
    const char *prefix;
    const char *extension;
    TF_NameMode_t name_mode;
    uint32_t max_records;
    uint32_t max_file_bytes;
    uint16_t max_files;
    TF_FullPolicy_t full_policy;
    uint16_t sync_every;
    uint32_t sequence_seed;
    TF_CustomNameFn custom_name;
} TF_StreamRule_t;

#define TF_TEST_SD_INIT          (1UL << 0)
#define TF_TEST_SD_LAYOUT        (1UL << 1)
#define TF_TEST_SD_RW            (1UL << 2)
#define TF_TEST_SD_ID            (1UL << 3)
#define TF_TEST_SD_RESTORE       (1UL << 4)
#define TF_TEST_FL_ID            (1UL << 5)
#define TF_TEST_FL_RESTORE       (1UL << 6)
#define TF_TEST_ALL_PASS         0x0000007FUL

/* 初始化 TF 卡；其他 SD 接口在需要时也会自动尝试初始化。 */
uint8_t TF_Init(void);

/* 按字节地址进行原始读写。SD_Write 采用 512 字节的“读出—修改—写回”，
 * 会保留目标范围外的字节，并且不会发送擦除命令。 */
uint8_t SD_Read(uint32_t address, uint8_t *data, uint32_t size);
uint8_t SD_Write(uint32_t address, const uint8_t *data, uint32_t size);

/* 持久化的 16 位设备 ID；读取失败或数据无效时返回 TF_ID_INVALID。 */
uint16_t ID_Read_SD(void);
uint16_t ID_Read_FL(void);
uint8_t ID_Write_SD(uint16_t id);
uint8_t ID_Write_FL(uint16_t id);

TF_Error_t TF_GetLastError(void);

/* 会临时改写介质、但结束时恢复原内容的硬件自检。
 * 测试前备份、测试后恢复 SD 保留扇区和外部 Flash 的 ID 扇区。 */
uint32_t TF_SelfTest(void);

/* 通用 FatFs 存储通道引擎。
 * 以下接口均为同步调用，禁止在中断中使用。
 * TF_FileEngineInit 会保存规则表指针，因此规则表必须是静态或全局变量，
 * 不能使用函数内部的局部数组。 */
uint8_t TF_FileEngineInit(const TF_StreamRule_t *rules, uint8_t stream_count);
uint8_t TF_FileEngineReady(void);

/* 向指定存储通道追加一条完整记录。写入前先检查是否需要换文件，因此
 * max_records=10 时，连续成功写入 21 条将得到 10/10/1 三个文件。
 * 返回成功只表示数据已经交给 FatFs；在向上位机报告“可靠停止”之前，
 * 还必须调用 TF_StreamFlush 或 TF_FileEngineCloseAll。 */
uint8_t TF_StreamWrite(uint8_t stream_id,
                       const TF_Time_t *time,
                       const void *data,
                       uint16_t size);
uint8_t TF_StreamRotate(uint8_t stream_id, const TF_Time_t *time);
uint8_t TF_StreamFlush(uint8_t stream_id);
uint8_t TF_StreamClose(uint8_t stream_id);
uint8_t TF_FileEngineFlushAll(void);
uint8_t TF_FileEngineCloseAll(void);

uint32_t TF_StreamRecordCount(uint8_t stream_id);
uint16_t TF_StreamFileCount(uint8_t stream_id);
const char *TF_StreamCurrentPath(uint8_t stream_id);

/* 固定路径读写接口用于 config.ini 等文件。
 * 路径必须包含逻辑盘符，例如 "0:/CONFIG.INI"。 */
uint8_t TF_FileReadAll(const char *path,
                       void *buffer,
                       uint16_t capacity,
                       uint16_t *read_size);
uint8_t TF_FileWriteAll(const char *path,
                        const void *data,
                        uint16_t size);
uint8_t TF_FileExists(const char *path);

typedef uint8_t (*TF_ManagedNameBuilder_t)(uint8_t rule,
                                           uint32_t sequence,
                                           char *output,
                                           uint16_t output_size);

uint8_t TF_ManagedInit(void);

TF_Error_t TF_ManagedWrite(uint8_t folder_rule,
                           uint16_t max_folders,
                           uint16_t max_files_per_folder,
                           uint8_t file_rule,
                           uint32_t max_records_per_file,
                           uint8_t mode,
                           const char *section,
                           const TF_Time_t *time,
                           const uint8_t *data,
                           uint16_t data_length,
                           const char *header, /* 可选表头；传NULL或空字符串时不写表头 */
                           TF_ManagedNameBuilder_t folder_builder,
                           TF_ManagedNameBuilder_t file_builder);

TF_Error_t TF_ManagedRead(uint8_t folder_rule,
                          uint8_t file_rule,
                          uint8_t mode,
                          uint16_t record_count,
                          TF_ManagedNameBuilder_t folder_builder,
                          TF_ManagedNameBuilder_t file_builder,
                          float *values,
                          uint16_t value_capacity,
                          uint16_t *value_count,
                          char *strings,
                          uint16_t string_size,
                          uint16_t string_capacity,
                          uint16_t *string_count,
                          uint16_t *selected_count);

													
TF_Error_t TF_CreateDirectory(const char *path);												
			
/* 将TF错误码转换成便于串口显示的错误名称 */
const char *TF_ErrorText(TF_Error_t error);												
#endif

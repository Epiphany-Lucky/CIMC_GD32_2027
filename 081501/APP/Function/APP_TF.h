#ifndef __APP_TF_H
#define __APP_TF_H

#include "TF.h"
#include <stdint.h>

#define APP_TF_STORE_SIZE          512U    /* TF_Store写入缓冲区的大小，最多临时保存512字节待写入数据。 */
#define APP_TF_READ_MAX_RECORDS    50U    /* APP_TF_Read()一次最多读取并保存50条记录。 */
#define APP_TF_READ_STRING_SIZE    128U  /* 每条字符串记录的缓冲区大小，最多保存127个有效字符和结尾'\0'。 */

//命名规则
#define APP_TF_NAME_1_FIXED        1U
#define APP_TF_NAME_2_DATE         2U
#define APP_TF_NAME_3_DATETIME     3U
#define APP_TF_NAME_4_SEQUENCE     4U
#define APP_TF_NAME_5_DEVICE_ID    5U
#define APP_TF_NAME_6_CUSTOM1      6U
#define APP_TF_NAME_7_CUSTOM2      7U
#define APP_TF_NAME_8_CUSTOM3      8U

typedef TF_Error_t APP_TF_Result_t;

#define APP_TF_OK                  TF_OK
#define APP_TF_ERROR_PARAM         TF_ERROR_PARAM       // 参数错误，不合法
#define APP_TF_ERROR_NOT_READY     TF_ERROR_NOT_READY   // TF卡未初始化或者未挂载
#define APP_TF_ERROR_STORAGE       TF_ERROR_FS          // 文件系统错误
#define APP_TF_ERROR_NAME          TF_ERROR_NAME        // 文件名或路径错误
#define APP_TF_ERROR_FULL          TF_ERROR_FULL        // 存储空间或资源不足
#define APP_TF_ERROR_NOT_FOUND     TF_ERROR_NOT_FOUND   // 文件、目录、记录、键或配置项不存在
#define APP_TF_ERROR_FORMAT        TF_ERROR_FORMAT      // 记录内容、键值行、配置文件或读取内容格式不符合要求
#define APP_TF_ERROR_OVERFLOW      TF_ERROR_OVERFLOW    // 读取数据、拼接路径、生成字符串或记录数量超过缓冲区容量
#define APP_TF_ERROR_UNSUPPORTED   TF_ERROR_UNSUPPORTED // 使用了驱动尚未实现的模式、文件系统类型或功能

typedef enum
{
    TF_WRITE_APPEND = 0, // 追加写入
    TF_WRITE_UPDATE_KEY, // 更新指定键值，如ratio、limit，通常需要配合section参数
    TF_WRITE_OVERWRITE   // 覆盖写入
} APP_TF_WriteMode_t;

typedef enum
{
    TF_READ_FIRST = 0, // 从文件开头读取最早的若干条记录
    TF_READ_LAST       // 从文件末尾读取最新的若干条记录
} APP_TF_ReadMode_t;

typedef struct
{
    TF_Time_t time;       // 当前日期和时间，例如2026-08-13 15:30:20
    uint16_t device_id;   // 当前设备编号
    uint16_t boot_count;  // 设备启动次数，可用于区分每次开机生成的数据文件，例如BOOT001.TXT、BOOT002.TXT
    uint16_t channel;     // 采集通道编号，可用于生成不同通道的文件名
} APP_TF_NameContext_t;

extern uint8_t TF_Store[APP_TF_STORE_SIZE];
extern uint16_t TF_StoreLength;

extern float TF_Read_Value[APP_TF_READ_MAX_RECORDS];
extern char TF_Read_String[APP_TF_READ_MAX_RECORDS][APP_TF_READ_STRING_SIZE];
extern uint16_t TF_Read_ValueCount;
extern uint16_t TF_Read_StringCount;
extern uint16_t TF_Read_RecordCount;

extern APP_TF_NameContext_t APP_TF_NameContext;

uint8_t APP_TF_StoreMake(const char *format, ...);
uint8_t APP_TF_StoreAppend(const char *format, ...);
uint8_t APP_TF_StoreHex(const uint8_t *data,
                        uint16_t length,
                        const char *separator);


APP_TF_Result_t APP_TF_Init(void);


/* 将当前变比和阈值同步到TF卡config.ini */
APP_TF_Result_t APP_TF_SaveConfig(void);

APP_TF_Result_t APP_TF_Read(uint8_t folder_name_rule,
                            uint8_t file_name_rule,
                            APP_TF_ReadMode_t mode,
                            uint16_t record_count);

APP_TF_Result_t APP_TF_Write(uint8_t folder_name_rule,
                             uint16_t max_folders,
                             uint16_t max_files_per_folder,
                             uint8_t file_name_rule,
                             uint32_t max_records_per_file,
                             APP_TF_WriteMode_t mode,
                             const char *section,
                             const char *header); /* 可选表头；不需要时传NULL */

/* 保存三通道数据，每个新数据文件自动写入固定表头。 */
APP_TF_Result_t TF_Save3(/*uint32_t time,*/ float ch0, float ch1, float ch2);

void APP_TF_RecordTask(void);//TF卡周期记录任务
														 
void APP_TF_Task(void);

#endif

#include "TF.h"
#include "gd32f4xx.h"
#include "sdcard.h"
#include <stdbool.h>

/* 工程自带的 FatFs integer.h 依赖一个未使用的 USB 示例头文件。
 * 在此按照 R0.07e 的定义提供整数类型，使 TF.c 能直接使用 ff.h，
 * 避免把无关的 USB 协议栈引入当前应用。 */
#ifndef _INTEGER
#define _INTEGER
typedef int INT;
typedef unsigned int UINT;
typedef signed char CHAR;
typedef unsigned char UCHAR;
typedef unsigned char BYTE;
typedef short SHORT;
typedef unsigned short USHORT;
typedef unsigned short WORD;
typedef unsigned short WCHAR;
typedef long LONG;
typedef unsigned long ULONG;
typedef unsigned long DWORD;
#ifndef FALSE
#define FALSE false
#define TRUE true
#endif
#endif

#include "../../Library/Third_Party/fat_fs/inc/ff.h"
#include "../../Library/Third_Party/fat_fs/inc/diskio.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 避免 TF.c 通过 SPI_FLASH.h -> HeaderFiles.h 间接包含整个工程头文件，
 * 否则会在本目标文件中额外引入一份静态 OLED 字库。 */
#define SPI_FLASH_SECTOR_SIZE 4096UL
extern void spi_flash_sector_erase(uint32_t sector_addr);
extern void spi_flash_buffer_write(uint8_t *pbuffer, uint32_t write_addr,
                                   uint32_t num_byte_to_write);
extern void spi_flash_buffer_read(uint8_t *pbuffer, uint32_t read_addr,
                                  uint16_t num_byte_to_read);

#define TF_ID_MAGIC            0x54464944UL /* "TFID" */
#define TF_ID_CHECK_XOR        0xA55AU
#define TF_FAT_ID_SECTOR       31UL

typedef struct
{
    uint32_t magic;
    uint16_t id;
    uint16_t check;
} TF_IdRecord_t;

static uint8_t s_sd_initialized;
static uint8_t s_sector_buffer[TF_SD_BLOCK_SIZE];
static TF_Error_t s_last_error = TF_OK;
static uint32_t s_card_sector_count;
static TF_Time_t s_fat_time_hint = {2026U, 1U, 1U, 0U, 0U, 0U};

static uint8_t tf_ensure_initialized(void);
static uint8_t tf_read_sector(uint32_t sector, uint8_t *data);
static uint8_t tf_write_sector(uint32_t sector, const uint8_t *data);

uint8_t TF_Init(void)
{
    sd_error_enum status;
    sd_card_info_struct card_info;
    uint32_t card_status;

    s_sd_initialized = 0U;
    s_card_sector_count = 0UL;
    s_last_error = TF_ERROR_NOT_READY;

    status = sd_init();
    if(status == SD_OK) {
        status = sd_card_information_get(&card_info);
        if(status == SD_OK) {
            s_card_sector_count = card_info.card_capacity / TF_SD_BLOCK_SIZE;
        }
    }
    if(status == SD_OK) {
        status = sd_card_select_deselect(card_info.card_rca);
    }
    if(status == SD_OK) {
        status = sd_cardstatus_get(&card_status);
    }
    if((status != SD_OK) || ((card_status & 0x02000000UL) != 0UL)) {
        s_last_error = TF_ERROR_NOT_READY;
        return 0U;
    }
    status = sd_bus_mode_config(SDIO_BUSMODE_4BIT);
    if(status == SD_OK) {
        status = sd_transfer_mode_config(SD_POLLING_MODE);
    }
    if(status != SD_OK) {
        s_last_error = TF_ERROR_RESPONSE;
        return 0U;
    }

    s_sd_initialized = 1U;
    s_last_error = TF_OK;
    return 1U;
}

/* FatFs R0.07e 的 SDIO 磁盘适配层。工程需要编译 ff.c，但不能再同时编译
 * 自带的占位 diskio.c/fattime.c，因为这些接口已经由 TF.c 实现。 */
DSTATUS disk_initialize(BYTE drive)
{
    if(drive != 0U) {
        return STA_NOINIT;
    }
    return TF_Init() ? 0U : STA_NOINIT;
}

DSTATUS disk_status(BYTE drive)
{
    if((drive != 0U) || (s_sd_initialized == 0U)) {
        return STA_NOINIT;
    }
    return 0U;
}

DRESULT disk_read(BYTE drive, BYTE *buffer, DWORD sector, BYTE count)
{
    BYTE index;

    if((drive != 0U) || (buffer == NULL) || (count == 0U)) {
        return RES_PARERR;
    }
    if(tf_ensure_initialized() == 0U) {
        return RES_NOTRDY;
    }
    for(index = 0U; index < count; index++) {
        if(tf_read_sector((uint32_t)sector + index,
                          &buffer[(uint32_t)index * TF_SD_BLOCK_SIZE]) == 0U) {
            return RES_ERROR;
        }
    }
    return RES_OK;
}

#if _READONLY == 0
DRESULT disk_write(BYTE drive, const BYTE *buffer, DWORD sector, BYTE count)
{
    BYTE index;

    if((drive != 0U) || (buffer == NULL) || (count == 0U)) {
        return RES_PARERR;
    }
    if(tf_ensure_initialized() == 0U) {
        return RES_NOTRDY;
    }
    for(index = 0U; index < count; index++) {
        if(tf_write_sector((uint32_t)sector + index,
                           &buffer[(uint32_t)index * TF_SD_BLOCK_SIZE]) == 0U) {
            return RES_ERROR;
        }
    }
    return RES_OK;
}
#endif

DRESULT disk_ioctl(BYTE drive, BYTE command, void *buffer)
{
    if(drive != 0U) {
        return RES_PARERR;
    }
    if(tf_ensure_initialized() == 0U) {
        return RES_NOTRDY;
    }

    switch(command) {
    case CTRL_SYNC:
        return RES_OK;
    case GET_SECTOR_COUNT:
        if(buffer == NULL) {
            return RES_PARERR;
        }
        *(DWORD *)buffer = s_card_sector_count;
        return (s_card_sector_count != 0UL) ? RES_OK : RES_ERROR;
    case GET_SECTOR_SIZE:
        if(buffer == NULL) {
            return RES_PARERR;
        }
        *(WORD *)buffer = (WORD)TF_SD_BLOCK_SIZE;
        return RES_OK;
    case GET_BLOCK_SIZE:
        if(buffer == NULL) {
            return RES_PARERR;
        }
        *(DWORD *)buffer = 1UL;
        return RES_OK;
    default:
        return RES_PARERR;
    }
}

DWORD get_fattime(void)
{
    uint16_t year = s_fat_time_hint.year;

    if(year < 1980U) {
        year = 1980U;
    } else if(year > 2107U) {
        year = 2107U;
    }
    return ((DWORD)(year - 1980U) << 25) |
           ((DWORD)(s_fat_time_hint.month & 0x0FU) << 21) |
           ((DWORD)(s_fat_time_hint.day & 0x1FU) << 16) |
           ((DWORD)(s_fat_time_hint.hour & 0x1FU) << 11) |
           ((DWORD)(s_fat_time_hint.minute & 0x3FU) << 5) |
           ((DWORD)(s_fat_time_hint.second / 2U) & 0x1FU);
}

static uint8_t tf_ensure_initialized(void)
{
    if(s_sd_initialized != 0U) {
        return 1U;
    }
    return TF_Init();
}

static uint8_t tf_read_sector(uint32_t sector, uint8_t *data)
{
    sd_error_enum status;

    status = sd_block_read((uint32_t *)data,
                           sector * TF_SD_BLOCK_SIZE,
                           (uint16_t)TF_SD_BLOCK_SIZE);
    if(status != SD_OK) {
        s_last_error = TF_ERROR_DATA;
        return 0U;
    }
    s_last_error = TF_OK;
    return 1U;
}

static uint8_t tf_write_sector(uint32_t sector, const uint8_t *data)
{
    sd_error_enum status;

    status = sd_block_write((uint32_t *)data,
                            sector * TF_SD_BLOCK_SIZE,
                            (uint16_t)TF_SD_BLOCK_SIZE);
    if(status != SD_OK) {
        s_last_error = TF_ERROR_DATA;
        return 0U;
    }
    s_last_error = TF_OK;
    return 1U;
}

uint8_t SD_Read(uint32_t address, uint8_t *data, uint32_t size)
{
    uint32_t sector;
    uint32_t offset;
    uint32_t chunk;

    if((data == NULL) && (size != 0UL)) {
        s_last_error = TF_ERROR_PARAM;
        return 0U;
    }
    if((size != 0UL) && ((address + size) < address)) {
        s_last_error = TF_ERROR_PARAM;
        return 0U;
    }
    if(size == 0UL) {
        s_last_error = TF_OK;
        return 1U;
    }
    if(tf_ensure_initialized() == 0U) {
        return 0U;
    }

    while(size != 0UL) {
        sector = address / TF_SD_BLOCK_SIZE;
        offset = address % TF_SD_BLOCK_SIZE;
        chunk = TF_SD_BLOCK_SIZE - offset;
        if(chunk > size) {
            chunk = size;
        }

        if(tf_read_sector(sector, s_sector_buffer) == 0U) {
            return 0U;
        }
        memcpy(data, &s_sector_buffer[offset], chunk);
        address += chunk;
        data += chunk;
        size -= chunk;
    }
    return 1U;
}

uint8_t SD_Write(uint32_t address, const uint8_t *data, uint32_t size)
{
    uint32_t sector;
    uint32_t offset;
    uint32_t chunk;

    if((data == NULL) && (size != 0UL)) {
        s_last_error = TF_ERROR_PARAM;
        return 0U;
    }
    if((size != 0UL) && ((address + size) < address)) {
        s_last_error = TF_ERROR_PARAM;
        return 0U;
    }
    if(size == 0UL) {
        s_last_error = TF_OK;
        return 1U;
    }
    if(tf_ensure_initialized() == 0U) {
        return 0U;
    }

    while(size != 0UL) {
        sector = address / TF_SD_BLOCK_SIZE;
        offset = address % TF_SD_BLOCK_SIZE;
        chunk = TF_SD_BLOCK_SIZE - offset;
        if(chunk > size) {
            chunk = size;
        }

        /* 必须先读出整个扇区，确保目标范围以外的字节不被破坏。 */
        if(tf_read_sector(sector, s_sector_buffer) == 0U) {
            return 0U;
        }
        memcpy(&s_sector_buffer[offset], data, chunk);
        if(tf_write_sector(sector, s_sector_buffer) == 0U) {
            return 0U;
        }

        address += chunk;
        data += chunk;
        size -= chunk;
    }
    return 1U;
}

static uint16_t tf_get_u16(const uint8_t *data)
{
    return (uint16_t)((uint16_t)data[0] | ((uint16_t)data[1] << 8));
}

static uint32_t tf_get_u32(const uint8_t *data)
{
    return (uint32_t)data[0] |
           ((uint32_t)data[1] << 8) |
           ((uint32_t)data[2] << 16) |
           ((uint32_t)data[3] << 24);
}

/* 定位 FAT32 的第 31 个保留扇区，避免把设备 ID 写入 FAT 表或数据区。 */
static uint8_t tf_sd_id_address(uint32_t *address)
{
    uint32_t volume_start = 0UL;
    uint32_t reserved;
    uint16_t bytes_per_sector;
    uint16_t fs_info;
    uint16_t backup_boot;

    if(tf_read_sector(0UL, s_sector_buffer) == 0U) {
        return 0U;
    }
    if((s_sector_buffer[510] != 0x55U) || (s_sector_buffer[511] != 0xAAU)) {
        s_last_error = TF_ERROR_LAYOUT;
        return 0U;
    }

    bytes_per_sector = tf_get_u16(&s_sector_buffer[11]);
    if(bytes_per_sector != TF_SD_BLOCK_SIZE) {
        volume_start = tf_get_u32(&s_sector_buffer[454]); /* MBR partition 1 LBA */
        if((volume_start == 0UL) ||
           (tf_read_sector(volume_start, s_sector_buffer) == 0U)) {
            s_last_error = TF_ERROR_LAYOUT;
            return 0U;
        }
        if((s_sector_buffer[510] != 0x55U) ||
           (s_sector_buffer[511] != 0xAAU)) {
            s_last_error = TF_ERROR_LAYOUT;
            return 0U;
        }
        bytes_per_sector = tf_get_u16(&s_sector_buffer[11]);
    }

    reserved = tf_get_u16(&s_sector_buffer[14]);
    fs_info = tf_get_u16(&s_sector_buffer[48]);
    backup_boot = tf_get_u16(&s_sector_buffer[50]);
    if((bytes_per_sector != TF_SD_BLOCK_SIZE) ||
       (reserved <= TF_FAT_ID_SECTOR) ||
       (fs_info == TF_FAT_ID_SECTOR) ||
       (backup_boot == TF_FAT_ID_SECTOR) ||
       (volume_start > (0xFFFFFFFFUL / TF_SD_BLOCK_SIZE) - TF_FAT_ID_SECTOR)) {
        s_last_error = TF_ERROR_LAYOUT;
        return 0U;
    }

    *address = (volume_start + TF_FAT_ID_SECTOR) * TF_SD_BLOCK_SIZE;
    return 1U;
}

static uint8_t tf_id_valid(const TF_IdRecord_t *record)
{
    return (uint8_t)((record->magic == TF_ID_MAGIC) &&
                     (record->id != 0U) &&
                     (record->id != TF_ID_INVALID) &&
                     (record->check == (uint16_t)(record->id ^ TF_ID_CHECK_XOR)));
}

uint16_t ID_Read_SD(void)
{
    uint32_t address;
    TF_IdRecord_t record;

    if(tf_ensure_initialized() == 0U ||
       tf_sd_id_address(&address) == 0U ||
       SD_Read(address, (uint8_t *)&record, sizeof(record)) == 0U ||
       tf_id_valid(&record) == 0U) {
        return TF_ID_INVALID;
    }
    return record.id;
}

uint8_t ID_Write_SD(uint16_t id)
{
    uint32_t address;
    TF_IdRecord_t record;
    TF_IdRecord_t verify;

    if((id == 0U) || (id == TF_ID_INVALID)) {
        s_last_error = TF_ERROR_PARAM;
        return 0U;
    }
    if(tf_ensure_initialized() == 0U || tf_sd_id_address(&address) == 0U) {
        return 0U;
    }

    record.magic = TF_ID_MAGIC;
    record.id = id;
    record.check = (uint16_t)(id ^ TF_ID_CHECK_XOR);
    if(SD_Write(address, (const uint8_t *)&record, sizeof(record)) == 0U ||
       SD_Read(address, (uint8_t *)&verify, sizeof(verify)) == 0U ||
       memcmp(&record, &verify, sizeof(record)) != 0) {
        s_last_error = TF_ERROR_VERIFY;
        return 0U;
    }
    s_last_error = TF_OK;
    return 1U;
}

uint16_t ID_Read_FL(void)
{
    TF_IdRecord_t record;

    spi_flash_buffer_read((uint8_t *)&record, TF_FLASH_ID_ADDRESS,
                          (uint16_t)sizeof(record));
    if(tf_id_valid(&record) == 0U) {
        return TF_ID_INVALID;
    }
    return record.id;
}

uint8_t ID_Write_FL(uint16_t id)
{
    TF_IdRecord_t record;
    TF_IdRecord_t verify;

    if((id == 0U) || (id == TF_ID_INVALID)) {
        s_last_error = TF_ERROR_PARAM;
        return 0U;
    }

    record.magic = TF_ID_MAGIC;
    record.id = id;
    record.check = (uint16_t)(id ^ TF_ID_CHECK_XOR);

    /* NOR Flash 的位从 0 恢复为 1 前必须擦除。
     * 0x1000 是专用扇区，因此不会擦除其他业务数据。 */
    spi_flash_sector_erase(TF_FLASH_ID_ADDRESS);
    spi_flash_buffer_write((uint8_t *)&record, TF_FLASH_ID_ADDRESS,
                           sizeof(record));
    spi_flash_buffer_read((uint8_t *)&verify, TF_FLASH_ID_ADDRESS,
                          (uint16_t)sizeof(verify));
    if(memcmp(&record, &verify, sizeof(record)) != 0) {
        s_last_error = TF_ERROR_VERIFY;
        return 0U;
    }
    s_last_error = TF_OK;
    return 1U;
}

TF_Error_t TF_GetLastError(void)
{
    return s_last_error;
}




/*
 * 将TF错误码转换成具体错误名称。
 * 返回的是固定字符串，不需要释放内存。
 */
const char *TF_ErrorText(TF_Error_t error)
{
    switch(error)
    {
    case TF_OK:
        return "TF_OK";

    case TF_ERROR_PARAM:
        return "TF_ERROR_PARAM";

    case TF_ERROR_NOT_READY:
        return "TF_ERROR_NOT_READY";

    case TF_ERROR_TIMEOUT:
        return "TF_ERROR_TIMEOUT";

    case TF_ERROR_RESPONSE:
        return "TF_ERROR_RESPONSE";

    case TF_ERROR_DATA:
        return "TF_ERROR_DATA";

    case TF_ERROR_LAYOUT:
        return "TF_ERROR_LAYOUT";

    case TF_ERROR_VERIFY:
        return "TF_ERROR_VERIFY";

    case TF_ERROR_FS:
        return "TF_ERROR_FS";

    case TF_ERROR_FULL:
        return "TF_ERROR_FULL";

    case TF_ERROR_NAME:
        return "TF_ERROR_NAME";

    case TF_ERROR_STATE:
        return "TF_ERROR_STATE";

    case TF_ERROR_UNSUPPORTED:
        return "TF_ERROR_UNSUPPORTED";

    case TF_ERROR_NOT_FOUND:
        return "TF_ERROR_NOT_FOUND";

    case TF_ERROR_FORMAT:
        return "TF_ERROR_FORMAT";

    case TF_ERROR_OVERFLOW:
        return "TF_ERROR_OVERFLOW";

    default:
        return "TF_ERROR_UNKNOWN";
    }
}







uint32_t TF_SelfTest(void)
{
    static uint8_t sd_backup[TF_SD_BLOCK_SIZE];
    uint8_t flash_backup[sizeof(TF_IdRecord_t)];
    static const uint8_t test_data[19] = {
        0x43U, 0x49U, 0x4DU, 0x43U, 0x2DU, 0x54U, 0x46U, 0x2DU,
        0x54U, 0x45U, 0x53U, 0x54U, 0xA5U, 0x5AU, 0x00U, 0xFFU,
        0x36U, 0x34U, 0x69U
    };
    uint8_t verify[sizeof(test_data)];
    uint32_t result = 0UL;
    uint32_t sd_address = 0UL;
    uint8_t sd_saved = 0U;
    uint8_t flash_saved = 0U;

    if(TF_Init() != 0U) {
        result |= TF_TEST_SD_INIT;
        if(tf_sd_id_address(&sd_address) != 0U) {
            result |= TF_TEST_SD_LAYOUT;
            if(SD_Read(sd_address, sd_backup, sizeof(sd_backup)) != 0U) {
                sd_saved = 1U;

                if(SD_Write(sd_address + 128UL, test_data,
                            sizeof(test_data)) != 0U &&
                   SD_Read(sd_address + 128UL, verify,
                           sizeof(verify)) != 0U &&
                   memcmp(test_data, verify, sizeof(test_data)) == 0) {
                    result |= TF_TEST_SD_RW;
                }

                if(ID_Write_SD(0x5A3CU) != 0U &&
                   ID_Read_SD() == 0x5A3CU) {
                    result |= TF_TEST_SD_ID;
                }
            }
        }
    }

    if(sd_saved != 0U) {
        if(SD_Write(sd_address, sd_backup, sizeof(sd_backup)) != 0U &&
           SD_Read(sd_address, s_sector_buffer,
                   sizeof(s_sector_buffer)) != 0U &&
           memcmp(sd_backup, s_sector_buffer, sizeof(sd_backup)) == 0) {
            result |= TF_TEST_SD_RESTORE;
        }
    }

    spi_flash_buffer_read(flash_backup, TF_FLASH_ID_ADDRESS,
                          (uint16_t)sizeof(flash_backup));
    flash_saved = 1U;
    if(ID_Write_FL(0x5A3CU) != 0U && ID_Read_FL() == 0x5A3CU) {
        result |= TF_TEST_FL_ID;
    }

    if(flash_saved != 0U) {
        spi_flash_sector_erase(TF_FLASH_ID_ADDRESS);
        spi_flash_buffer_write(flash_backup, TF_FLASH_ID_ADDRESS,
                               sizeof(flash_backup));
        spi_flash_buffer_read(verify, TF_FLASH_ID_ADDRESS,
                              (uint16_t)sizeof(flash_backup));
        if(memcmp(flash_backup, verify, sizeof(flash_backup)) == 0) {
            result |= TF_TEST_FL_RESTORE;
        }
    }

    return result | ((uint32_t)s_last_error << 24);
}

typedef struct
{
    FIL file;
    uint8_t opened;
    uint32_t record_count;
    uint32_t sequence;
    uint16_t file_count;
    uint16_t unsynced_records;
    char path[TF_MAX_PATH_LENGTH];
} TF_StreamState_t;

static FATFS s_file_system;
static const TF_StreamRule_t *s_stream_rules;
static TF_StreamState_t s_stream_states[TF_MAX_STREAMS];
static uint8_t s_stream_count;
static uint8_t s_file_engine_ready;

static void tf_invalidate_file_engine(void)
{
    uint8_t index;

    s_file_engine_ready = 0U;
    for(index = 0U; index < s_stream_count; index++) {
        s_stream_states[index].opened = 0U;
        s_stream_states[index].unsynced_records = 0U;
    }
}

static void tf_set_fs_error(FRESULT result)
{
    switch(result) {
    case FR_OK:
        s_last_error = TF_OK;
        break;
    case FR_NOT_READY:
    case FR_NOT_ENABLED:
    case FR_INVALID_DRIVE:
        s_last_error = TF_ERROR_NOT_READY;
        tf_invalidate_file_engine();
        break;
    case FR_DISK_ERR:
        s_last_error = TF_ERROR_DATA;
        tf_invalidate_file_engine();
        break;
    case FR_INVALID_NAME:
    case FR_NO_PATH:
        s_last_error = TF_ERROR_NAME;
        break;
    case FR_DENIED:
    case FR_WRITE_PROTECTED:
        s_last_error = TF_ERROR_FULL;
        break;
    case FR_TIMEOUT:
        s_last_error = TF_ERROR_TIMEOUT;
        break;
    default:
        s_last_error = TF_ERROR_FS;
        break;
    }
}

static uint8_t tf_stream_valid(uint8_t stream_id)
{
    if((s_file_engine_ready == 0U) ||
       (s_stream_rules == NULL) ||
       (stream_id >= s_stream_count) ||
       (s_stream_rules[stream_id].enabled == 0U)) {
        s_last_error = TF_ERROR_STATE;
        return 0U;
    }
    return 1U;
}

static uint8_t tf_path_join(char *path,
                            uint16_t path_size,
                            const char *directory,
                            const char *name)
{
    int length;
    uint32_t directory_length;

    if((path == NULL) || (directory == NULL) || (name == NULL) ||
       (path_size == 0U)) {
        s_last_error = TF_ERROR_PARAM;
        return 0U;
    }

    directory_length = (uint32_t)strlen(directory);
    if((directory_length != 0UL) &&
       (directory[directory_length - 1UL] == '/')) {
        length = snprintf(path, path_size, "%s%s", directory, name);
    } else {
        length = snprintf(path, path_size, "%s/%s", directory, name);
    }
    if((length < 0) || ((uint32_t)length >= path_size)) {
        s_last_error = TF_ERROR_NAME;
        return 0U;
    }
    return 1U;
}

static uint16_t tf_directory_file_count(const char *directory)
{
    DIR dir;
    FILINFO info;
    FRESULT result;
    uint16_t count = 0U;

    result = f_opendir(&dir, directory);
    if(result != FR_OK) {
        tf_set_fs_error(result);
        return 0U;
    }

    for(;;) {
        result = f_readdir(&dir, &info);
        if((result != FR_OK) || (info.fname[0] == '\0')) {
            break;
        }
        if((info.fattrib & AM_DIR) == 0U) {
            count++;
        }
    }
    if(result != FR_OK) {
        tf_set_fs_error(result);
    }
    return count;
}

static uint8_t tf_delete_oldest_file(const char *directory)
{
    DIR dir;
    FILINFO info;
    FRESULT result;
    uint32_t oldest_stamp = 0xFFFFFFFFUL;
    char oldest_name[13];
    char oldest_path[TF_MAX_PATH_LENGTH];

    oldest_name[0] = '\0';
    result = f_opendir(&dir, directory);
    if(result != FR_OK) {
        tf_set_fs_error(result);
        return 0U;
    }

    for(;;) {
        uint32_t stamp;

        result = f_readdir(&dir, &info);
        if((result != FR_OK) || (info.fname[0] == '\0')) {
            break;
        }
        if((info.fattrib & AM_DIR) != 0U) {
            continue;
        }
        stamp = ((uint32_t)info.fdate << 16) | info.ftime;
        if((oldest_name[0] == '\0') || (stamp < oldest_stamp)) {
            oldest_stamp = stamp;
            strncpy(oldest_name, info.fname, sizeof(oldest_name) - 1U);
            oldest_name[sizeof(oldest_name) - 1U] = '\0';
        }
    }
    if(result != FR_OK) {
        tf_set_fs_error(result);
        return 0U;
    }
    if(oldest_name[0] == '\0') {
        s_last_error = TF_ERROR_FULL;
        return 0U;
    }
    if(tf_path_join(oldest_path, sizeof(oldest_path), directory,
                    oldest_name) == 0U) {
        return 0U;
    }
    result = f_unlink(oldest_path);
    if(result != FR_OK) {
        tf_set_fs_error(result);
        return 0U;
    }
    return 1U;
}

static uint8_t tf_prepare_new_file_slot(uint8_t stream_id)
{
    const TF_StreamRule_t *rule = &s_stream_rules[stream_id];
    TF_StreamState_t *state = &s_stream_states[stream_id];

    state->file_count = tf_directory_file_count(rule->directory);
    if((rule->max_files == 0U) ||
       (state->file_count < rule->max_files)) {
        return 1U;
    }

    if(rule->full_policy == TF_FULL_CONTINUE) {
        return 1U;
    }
    if(rule->full_policy == TF_FULL_DELETE_OLDEST) {
        if(tf_delete_oldest_file(rule->directory) == 0U) {
            return 0U;
        }
        if(state->file_count != 0U) {
            state->file_count--;
        }
        return 1U;
    }

    s_last_error = TF_ERROR_FULL;
    return 0U;
}

static uint8_t tf_build_file_name(uint8_t stream_id,
                                  const TF_Time_t *time,
                                  char *name,
                                  uint16_t name_size)
{
    const TF_StreamRule_t *rule = &s_stream_rules[stream_id];
    TF_StreamState_t *state = &s_stream_states[stream_id];
    int length = -1;

    if((rule->prefix == NULL) || (rule->extension == NULL)) {
        s_last_error = TF_ERROR_PARAM;
        return 0U;
    }

    switch(rule->name_mode) {
    case TF_NAME_FIXED:
        length = snprintf(name, name_size, "%s%s",
                          rule->prefix, rule->extension);
        break;
    case TF_NAME_DATETIME:
        if(time == NULL) {
            s_last_error = TF_ERROR_PARAM;
            return 0U;
        }
        length = snprintf(name, name_size,
                          "%s%04u%02u%02u%02u%02u%02u%s",
                          rule->prefix,
                          time->year, time->month, time->day,
                          time->hour, time->minute, time->second,
                          rule->extension);
        break;
    case TF_NAME_SEQUENCE:
        length = snprintf(name, name_size, "%s%04lu%s",
                          rule->prefix, (unsigned long)state->sequence,
                          rule->extension);
        break;
    case TF_NAME_BOOT_ID:
        length = snprintf(name, name_size, "%s%lu%s",
                          rule->prefix, (unsigned long)rule->sequence_seed,
                          rule->extension);
        break;
    case TF_NAME_CUSTOM:
        if((rule->custom_name == NULL) ||
           (rule->custom_name(name, name_size, state->sequence, time) == 0U)) {
            s_last_error = TF_ERROR_NAME;
            return 0U;
        }
        return 1U;
    default:
        s_last_error = TF_ERROR_PARAM;
        return 0U;
    }

    if((length < 0) || ((uint32_t)length >= name_size)) {
        s_last_error = TF_ERROR_NAME;
        return 0U;
    }
    return 1U;
}

static uint8_t tf_stream_open(uint8_t stream_id, const TF_Time_t *time)
{
    const TF_StreamRule_t *rule = &s_stream_rules[stream_id];
    TF_StreamState_t *state = &s_stream_states[stream_id];
    FILINFO info;
    FRESULT result;
    char name[TF_MAX_PATH_LENGTH];
    uint8_t existed;
    uint16_t attempts = 0U;

    if(tf_prepare_new_file_slot(stream_id) == 0U ||
       tf_build_file_name(stream_id, time, name, sizeof(name)) == 0U ||
       tf_path_join(state->path, sizeof(state->path),
                    rule->directory, name) == 0U) {
        return 0U;
    }

    existed = (uint8_t)(f_stat(state->path, &info) == FR_OK);
    while((existed != 0U) &&
          (rule->name_mode == TF_NAME_SEQUENCE) &&
          (attempts < 10000U)) {
        state->sequence++;
        attempts++;
        if((tf_build_file_name(stream_id, time, name, sizeof(name)) == 0U) ||
           (tf_path_join(state->path, sizeof(state->path),
                         rule->directory, name) == 0U)) {
            return 0U;
        }
        existed = (uint8_t)(f_stat(state->path, &info) == FR_OK);
    }
    if((existed != 0U) && (rule->name_mode == TF_NAME_SEQUENCE)) {
        s_last_error = TF_ERROR_NAME;
        return 0U;
    }
    result = f_open(&state->file, state->path, FA_OPEN_ALWAYS | FA_WRITE);
    if(result != FR_OK) {
        tf_set_fs_error(result);
        return 0U;
    }
    result = f_lseek(&state->file, state->file.fsize);
    if(result != FR_OK) {
        f_close(&state->file);
        tf_set_fs_error(result);
        return 0U;
    }

    state->opened = 1U;
    state->record_count = 0UL;
    state->unsynced_records = 0U;
    state->sequence++;
    if(existed == 0U) {
        state->file_count++;
    }
    s_last_error = TF_OK;
    return 1U;
}

uint8_t TF_FileEngineInit(const TF_StreamRule_t *rules, uint8_t stream_count)
{
    uint8_t index;
    FRESULT result;

    if((rules == NULL) || (stream_count == 0U) ||
       (stream_count > TF_MAX_STREAMS)) {
        s_last_error = TF_ERROR_PARAM;
        return 0U;
    }

    TF_FileEngineCloseAll();
    memset(s_stream_states, 0, sizeof(s_stream_states));
    s_stream_rules = rules;
    s_stream_count = stream_count;
    s_file_engine_ready = 0U;

    if(TF_Init() == 0U) {
        return 0U;
    }
    result = f_mount(0U, &s_file_system);
    if(result != FR_OK) {
        tf_set_fs_error(result);
        return 0U;
    }

    for(index = 0U; index < stream_count; index++) {
        if(rules[index].enabled == 0U) {
            continue;
        }
        if((rules[index].directory == NULL) ||
           (rules[index].prefix == NULL) ||
           (rules[index].extension == NULL)) {
            s_last_error = TF_ERROR_PARAM;
            return 0U;
        }
        result = f_mkdir(rules[index].directory);
        if((result != FR_OK) && (result != FR_EXIST)) {
            tf_set_fs_error(result);
            return 0U;
        }
        s_stream_states[index].sequence = rules[index].sequence_seed;
        s_stream_states[index].file_count =
            tf_directory_file_count(rules[index].directory);
    }

    s_file_engine_ready = 1U;
    s_last_error = TF_OK;
    return 1U;
}

uint8_t TF_FileEngineReady(void)
{
    return s_file_engine_ready;
}

uint8_t TF_StreamWrite(uint8_t stream_id,
                       const TF_Time_t *time,
                       const void *data,
                       uint16_t size)
{
    const TF_StreamRule_t *rule;
    TF_StreamState_t *state;
    FRESULT result;
    UINT written = 0U;

    if((data == NULL) || (size == 0U)) {
        s_last_error = TF_ERROR_PARAM;
        return 0U;
    }
    if(tf_stream_valid(stream_id) == 0U) {
        return 0U;
    }

    rule = &s_stream_rules[stream_id];
    state = &s_stream_states[stream_id];
    if((time != NULL) &&
       (time->month >= 1U) && (time->month <= 12U) &&
       (time->day >= 1U) && (time->day <= 31U) &&
       (time->hour <= 23U) && (time->minute <= 59U) &&
       (time->second <= 59U)) {
        s_fat_time_hint = *time;
    }

    if(((rule->max_records != 0UL) &&
        (state->record_count >= rule->max_records)) ||
       ((rule->max_file_bytes != 0UL) && state->opened &&
        ((state->file.fsize + size) > rule->max_file_bytes))) {
        if(TF_StreamRotate(stream_id, time) == 0U) {
            return 0U;
        }
    }
    if((state->opened == 0U) &&
       (tf_stream_open(stream_id, time) == 0U)) {
        return 0U;
    }

    result = f_write(&state->file, data, size, &written);
    if((result != FR_OK) || (written != size)) {
        tf_set_fs_error((result == FR_OK) ? FR_DISK_ERR : result);
        return 0U;
    }

    state->record_count++;
    state->unsynced_records++;
    if((rule->sync_every != 0U) &&
       (state->unsynced_records >= rule->sync_every)) {
        if(TF_StreamFlush(stream_id) == 0U) {
            return 0U;
        }
    }
    s_last_error = TF_OK;
    return 1U;
}

uint8_t TF_StreamRotate(uint8_t stream_id, const TF_Time_t *time)
{
    if(tf_stream_valid(stream_id) == 0U) {
        return 0U;
    }
    if(TF_StreamClose(stream_id) == 0U) {
        return 0U;
    }
    return tf_stream_open(stream_id, time);
}

uint8_t TF_StreamFlush(uint8_t stream_id)
{
    TF_StreamState_t *state;
    FRESULT result;

    if(tf_stream_valid(stream_id) == 0U) {
        return 0U;
    }
    state = &s_stream_states[stream_id];
    if(state->opened == 0U) {
        s_last_error = TF_OK;
        return 1U;
    }
    result = f_sync(&state->file);
    if(result != FR_OK) {
        tf_set_fs_error(result);
        return 0U;
    }
    state->unsynced_records = 0U;
    s_last_error = TF_OK;
    return 1U;
}

uint8_t TF_StreamClose(uint8_t stream_id)
{
    TF_StreamState_t *state;
    FRESULT sync_result;
    FRESULT close_result;

    if((s_stream_rules == NULL) || (stream_id >= s_stream_count)) {
        s_last_error = TF_ERROR_PARAM;
        return 0U;
    }
    state = &s_stream_states[stream_id];
    if(state->opened == 0U) {
        s_last_error = TF_OK;
        return 1U;
    }

    sync_result = f_sync(&state->file);
    close_result = f_close(&state->file);
    state->opened = 0U;
    state->unsynced_records = 0U;
    state->path[0] = '\0';

    if(sync_result != FR_OK) {
        tf_set_fs_error(sync_result);
        return 0U;
    }
    if(close_result != FR_OK) {
        tf_set_fs_error(close_result);
        return 0U;
    }
    s_last_error = TF_OK;
    return 1U;
}

uint8_t TF_FileEngineFlushAll(void)
{
    uint8_t index;
    uint8_t success = 1U;

    for(index = 0U; index < s_stream_count; index++) {
        if((s_stream_rules != NULL) &&
           (s_stream_rules[index].enabled != 0U) &&
           (TF_StreamFlush(index) == 0U)) {
            success = 0U;
        }
    }
    return success;
}

uint8_t TF_FileEngineCloseAll(void)
{
    uint8_t index;
    uint8_t success = 1U;

    for(index = 0U; index < s_stream_count; index++) {
        if((s_stream_rules != NULL) &&
           (TF_StreamClose(index) == 0U)) {
            success = 0U;
        }
    }
    return success;
}

uint32_t TF_StreamRecordCount(uint8_t stream_id)
{
    if((s_stream_rules == NULL) || (stream_id >= s_stream_count)) {
        return 0UL;
    }
    return s_stream_states[stream_id].record_count;
}

uint16_t TF_StreamFileCount(uint8_t stream_id)
{
    if((s_stream_rules == NULL) || (stream_id >= s_stream_count)) {
        return 0U;
    }
    return s_stream_states[stream_id].file_count;
}

const char *TF_StreamCurrentPath(uint8_t stream_id)
{
    if((s_stream_rules == NULL) || (stream_id >= s_stream_count) ||
       (s_stream_states[stream_id].opened == 0U)) {
        return NULL;
    }
    return s_stream_states[stream_id].path;
}

uint8_t TF_FileReadAll(const char *path,
                       void *buffer,
                       uint16_t capacity,
                       uint16_t *read_size)
{
    FIL file;
    FRESULT result;
    UINT bytes_read = 0U;

    if((path == NULL) || (buffer == NULL) || (capacity == 0U)) {
        s_last_error = TF_ERROR_PARAM;
        return 0U;
    }
    result = f_open(&file, path, FA_OPEN_EXISTING | FA_READ);
    if(result != FR_OK) {
        tf_set_fs_error(result);
        return 0U;
    }
    result = f_read(&file, buffer, capacity, &bytes_read);
    f_close(&file);
    if(result != FR_OK) {
        tf_set_fs_error(result);
        return 0U;
    }
    if(read_size != NULL) {
        *read_size = (uint16_t)bytes_read;
    }
    s_last_error = TF_OK;
    return 1U;
}

uint8_t TF_FileWriteAll(const char *path,
                        const void *data,
													uint16_t size)//把一整块数据写入 TF 卡中的指定文件，采用的是“覆盖写入”模式 文件不存在创建 存在覆盖写入
{
    FIL file;
    FRESULT result;
    FRESULT sync_result;
    FRESULT close_result;
    UINT written = 0U;

    if((path == NULL) || ((data == NULL) && (size != 0U))) {
        s_last_error = TF_ERROR_PARAM;
        return 0U;
    }
    result = f_open(&file, path, FA_CREATE_ALWAYS | FA_WRITE);
    if(result != FR_OK) {
        tf_set_fs_error(result);
        return 0U;
    }
    result = f_write(&file, data, size, &written);
    sync_result = f_sync(&file);
    close_result = f_close(&file);
    if((result != FR_OK) || (written != size)) {
        tf_set_fs_error((result == FR_OK) ? FR_DISK_ERR : result);
        return 0U;
    }
    if(sync_result != FR_OK) {
        tf_set_fs_error(sync_result);
        return 0U;
    }
    if(close_result != FR_OK) {
        tf_set_fs_error(close_result);
        return 0U;
    }
    s_last_error = TF_OK;
    return 1U;
}

uint8_t TF_FileExists(const char *path)//判断 TF 卡中指定路径的文件或目录是否存在
{
    FILINFO info;

    if(path == NULL) {
        return 0U;
    }
    return (uint8_t)(f_stat(path, &info) == FR_OK);
}

#define TF_MANAGED_MAX_TARGETS       8U
#define TF_MANAGED_LINE_SIZE         516U
#define TF_MANAGED_READ_MAX          50U
#define TF_MANAGED_READ_STRING_SIZE  128U

typedef struct
{
    uint8_t used;
    uint8_t folder_rule;
    uint8_t file_rule;
    uint16_t max_folders;
    uint16_t max_files;
    uint32_t max_records;
    uint32_t folder_sequence;
    uint32_t file_sequence;
    uint32_t record_count;
    uint16_t folder_count;
    char folder_path[TF_MAX_PATH_LENGTH];
    char file_path[TF_MAX_PATH_LENGTH];
} TF_ManagedTarget_t;

static TF_ManagedTarget_t s_managed_targets[TF_MANAGED_MAX_TARGETS];
static char s_managed_read_ring[TF_MANAGED_READ_MAX][TF_MANAGED_READ_STRING_SIZE];
static uint8_t s_managed_ready;

static uint8_t tf_managed_make_directories(const char *folder)
{
    char path[TF_MAX_PATH_LENGTH];
    char *cursor;
    FRESULT result;

    if((folder == NULL) || (strlen(folder) >= sizeof(path))) {
        s_last_error = TF_ERROR_NAME;
        return 0U;
    }
    strcpy(path, folder);
    cursor = path;
    if((cursor[0] != '\0') && (cursor[1] == ':')) {
        cursor += 2;
    }
    while(*cursor != '\0') {
        if((*cursor == '/') && (cursor > path + 2)) {
            *cursor = '\0';
            result = f_mkdir(path);
            *cursor = '/';
            if((result != FR_OK) && (result != FR_EXIST)) {
                tf_set_fs_error(result);
                return 0U;
            }
        }
        cursor++;
    }
    result = f_mkdir(path);
    if((result != FR_OK) && (result != FR_EXIST)) {
        tf_set_fs_error(result);
        return 0U;
    }
    return 1U;
}


TF_Error_t TF_CreateDirectory(const char *path)
{
    if(s_managed_ready == 0U) {
        s_last_error = TF_ERROR_NOT_READY;
        return s_last_error;
    }
    if((path == NULL) || (path[0] == '\0')) {
        s_last_error = TF_ERROR_PARAM;
        return s_last_error;
    }
    if(tf_managed_make_directories(path) == 0U) {
        return s_last_error;
    }
    s_last_error = TF_OK;
    return TF_OK;
}



static uint32_t tf_managed_line_count(const char *path)
{
    static FIL file;
    static char line[TF_MANAGED_LINE_SIZE];
    uint32_t count = 0UL;

    if(f_open(&file, path, FA_OPEN_EXISTING | FA_READ) != FR_OK) {
        return 0UL;
    }
    while(f_gets(line, sizeof(line), &file) != NULL) {
        count++;
    }
    f_close(&file);
    return count;
}

static uint8_t tf_managed_add_suffix(char *name,
                                     uint16_t name_size,
                                     uint32_t sequence)
{
    char original[TF_MAX_PATH_LENGTH];
    char *dot;
    int length;

    if((name == NULL) || (strlen(name) >= sizeof(original))) {
        return 0U;
    }
    strcpy(original, name);
    dot = strrchr(original, '.');
    if(dot != NULL) {
        *dot = '\0';
        length = snprintf(name, name_size, "%s_%02lu.%s",
                          original, (unsigned long)sequence, dot + 1);
    } else {
        length = snprintf(name, name_size, "%s_%02lu",
                          original, (unsigned long)sequence);
    }
    return (uint8_t)((length >= 0) && ((uint32_t)length < name_size));
}

static uint8_t tf_managed_builder_uses_sequence(TF_ManagedNameBuilder_t builder,
                                                 uint8_t rule,
                                                 uint32_t sequence)
{
    char current[TF_MAX_PATH_LENGTH];
    char next[TF_MAX_PATH_LENGTH];

    if((builder == NULL) ||
       (builder(rule, sequence, current, sizeof(current)) == 0U) ||
       (builder(rule, sequence + 1UL, next, sizeof(next)) == 0U)) {
        return 0U;
    }
    return (uint8_t)(strcmp(current, next) != 0);
}

static uint8_t tf_managed_build_name(TF_ManagedNameBuilder_t builder,
                                     uint8_t rule,
                                     uint32_t sequence,
                                     char *output,
                                     uint16_t output_size)
{
    if((builder == NULL) ||
       (builder(rule, sequence, output, output_size) == 0U)) {
        s_last_error = TF_ERROR_NAME;
        return 0U;
    }
    if((sequence != 0UL) &&
       (tf_managed_builder_uses_sequence(builder, rule, sequence) == 0U) &&
       (tf_managed_add_suffix(output, output_size, sequence) == 0U)) {
        s_last_error = TF_ERROR_NAME;
        return 0U;
    }
    return 1U;
}

static TF_ManagedTarget_t *tf_managed_target_get(uint8_t folder_rule,
                                                  uint16_t max_folders,
                                                  uint16_t max_files,
                                                  uint8_t file_rule,
                                                  uint32_t max_records)
{
    uint8_t index;
    TF_ManagedTarget_t *free_target = NULL;

    for(index = 0U; index < TF_MANAGED_MAX_TARGETS; index++) {
        if(s_managed_targets[index].used == 0U) {
            if(free_target == NULL) {
                free_target = &s_managed_targets[index];
            }
            continue;
        }
        if((s_managed_targets[index].folder_rule == folder_rule) &&
           (s_managed_targets[index].file_rule == file_rule)) {
            s_managed_targets[index].max_folders = max_folders;
            s_managed_targets[index].max_files = max_files;
            s_managed_targets[index].max_records = max_records;
            return &s_managed_targets[index];
        }
    }
    if(free_target == NULL) {
        return NULL;
    }
    memset(free_target, 0, sizeof(*free_target));
    free_target->used = 1U;
    free_target->folder_rule = folder_rule;
    free_target->file_rule = file_rule;
    free_target->max_folders = max_folders;
    free_target->max_files = max_files;
    free_target->max_records = max_records;
    return free_target;
}

static TF_ManagedTarget_t *tf_managed_target_find(uint8_t folder_rule,
                                                   uint8_t file_rule)
{
    uint8_t index;

    for(index = 0U; index < TF_MANAGED_MAX_TARGETS; index++) {
        if((s_managed_targets[index].used != 0U) &&
           (s_managed_targets[index].folder_rule == folder_rule) &&
           (s_managed_targets[index].file_rule == file_rule)) {
            return &s_managed_targets[index];
        }
    }
    return NULL;
}

static uint8_t tf_managed_data_length(const uint8_t *data,
                                      uint16_t data_length,
                                      uint16_t *line_length)
{
    uint16_t index;
    uint16_t effective = data_length;

    if((data == NULL) || (line_length == NULL) || (data_length == 0U)) {
        return 0U;
    }
    while((effective != 0U) &&
          ((data[effective - 1U] == '\r') ||
           (data[effective - 1U] == '\n'))) {
        effective--;
    }
    if(effective == 0U) {
        return 0U;
    }
    for(index = 0U; index < effective; index++) {
        if((data[index] == '\r') || (data[index] == '\n')) {
            return 0U;
        }
    }
    *line_length = effective;
    return 1U;
}

static TF_Error_t tf_managed_write_line(const char *path,
                                         uint8_t append,
                                         const uint8_t *data,
                                         uint16_t data_length)
{
    static FIL file;
    FRESULT result;
    FRESULT sync_result;
    FRESULT close_result;
    UINT written = 0U;
    uint16_t line_length;

    if(tf_managed_data_length(data, data_length, &line_length) == 0U) {
        return TF_ERROR_FORMAT;
    }
    result = f_open(&file, path,
                    append ? (FA_OPEN_ALWAYS | FA_WRITE) :
                             (FA_CREATE_ALWAYS | FA_WRITE));
    if(result != FR_OK) {
        tf_set_fs_error(result);
        return s_last_error;
    }
    if(append != 0U) {
        result = f_lseek(&file, file.fsize);
    }
    if(result == FR_OK) {
        result = f_write(&file, data, line_length, &written);
    }
    if((result == FR_OK) && (written == line_length)) {
        result = f_write(&file, "\r\n", 2U, &written);
        if((result == FR_OK) && (written != 2U)) {
            result = FR_DISK_ERR;
        }
    }
    sync_result = f_sync(&file);
    close_result = f_close(&file);
    if((result != FR_OK) || (sync_result != FR_OK) ||
       (close_result != FR_OK)) {
        tf_set_fs_error((result != FR_OK) ? result :
                        ((sync_result != FR_OK) ? sync_result : close_result));
        return s_last_error;
    }
    s_last_error = TF_OK;
    return TF_OK;
}

static char *tf_managed_trim(char *text)
{
    char *end;

    while((*text != '\0') && isspace((unsigned char)*text)) {
        text++;
    }
    end = text + strlen(text);
    while((end > text) && isspace((unsigned char)end[-1])) {
        end--;
    }
    *end = '\0';
    return text;
}

static uint8_t tf_managed_section_name(char *line, char **name)
{
    char *text = tf_managed_trim(line);
    size_t length = strlen(text);

    if((length < 2U) || (text[0] != '[') ||
       (text[length - 1U] != ']')) {
        return 0U;
    }
    text[length - 1U] = '\0';
    *name = tf_managed_trim(&text[1]);
    return 1U;
}

static uint8_t tf_managed_line_key(char *line, char **key)
{
    char *text = tf_managed_trim(line);
    char *equal;

    if((*text == '\0') || (*text == ';') || (*text == '#') ||
       (*text == '[')) {
        return 0U;
    }
    equal = strchr(text, '=');
    if(equal == NULL) {
        return 0U;
    }
    *equal = '\0';
    *key = tf_managed_trim(text);
    return (uint8_t)(**key != '\0');
}

static TF_Error_t tf_managed_update_key(const char *path,
                                         const char *section,
                                         const uint8_t *data,
                                         uint16_t data_length)
{
    static FIL source;
    static FIL temporary;
    static char temp_path[TF_MAX_PATH_LENGTH];
    static char backup_path[TF_MAX_PATH_LENGTH];
    static char line[TF_MANAGED_LINE_SIZE];
    static char parse[TF_MANAGED_LINE_SIZE];
    static char new_line[TF_MANAGED_LINE_SIZE];
    char new_key[TF_MANAGED_READ_STRING_SIZE];
    char *key_pointer;
    char *found_name;
    char *found_key;
    FRESULT result = FR_OK;
    FRESULT sync_result;
    FRESULT close_result;
    UINT written;
    uint16_t new_length;
    int temp_length;
    int backup_length;
    uint8_t in_section = (uint8_t)(section == NULL);
    uint8_t replaced = 0U;

    if((tf_managed_data_length(data, data_length, &new_length) == 0U) ||
       ((uint32_t)new_length + 3U > sizeof(new_line))) {
        return TF_ERROR_FORMAT;
    }
    memcpy(new_line, data, new_length);
    new_line[new_length] = '\0';
    strcpy(parse, new_line);
    if(tf_managed_line_key(parse, &key_pointer) == 0U) {
        return TF_ERROR_FORMAT;
    }
    if(strlen(key_pointer) >= sizeof(new_key)) {
        return TF_ERROR_OVERFLOW;
    }
    strcpy(new_key, key_pointer);

    temp_length = snprintf(temp_path, sizeof(temp_path), "%s.tmp", path);
    backup_length = snprintf(backup_path, sizeof(backup_path), "%s.bak", path);
    if((temp_length < 0) || ((uint32_t)temp_length >= sizeof(temp_path)) ||
       (backup_length < 0) || ((uint32_t)backup_length >= sizeof(backup_path))) {
        return TF_ERROR_NAME;
    }
    result = f_open(&source, path, FA_OPEN_EXISTING | FA_READ);
    if(result != FR_OK) {
        return TF_ERROR_NOT_FOUND;
    }
    f_unlink(temp_path);
    result = f_open(&temporary, temp_path, FA_CREATE_ALWAYS | FA_WRITE);
    if(result != FR_OK) {
        f_close(&source);
        tf_set_fs_error(result);
        return s_last_error;
    }

    result = FR_OK;
    while(f_gets(line, sizeof(line), &source) != NULL) {
        strcpy(parse, line);
        if(tf_managed_section_name(parse, &found_name) != 0U) {
            in_section = (uint8_t)((section == NULL) ||
                                   (strcmp(found_name, section) == 0));
        } else if((replaced == 0U) && (in_section != 0U)) {
            strcpy(parse, line);
            if((tf_managed_line_key(parse, &found_key) != 0U) &&
               (strcmp(found_key, new_key) == 0)) {
                written = 0U;
                result = f_write(&temporary, new_line, new_length, &written);
                if((result == FR_OK) && (written == new_length)) {
                    result = f_write(&temporary, "\r\n", 2U, &written);
                    if((result == FR_OK) && (written != 2U)) {
                        result = FR_DISK_ERR;
                    }
                } else if(result == FR_OK) {
                    result = FR_DISK_ERR;
                }
                replaced = 1U;
                if(result != FR_OK) {
                    break;
                }
                continue;
            }
        }
        written = 0U;
        {
            UINT length = (UINT)strlen(line);
            result = f_write(&temporary, line, length, &written);
            if((result != FR_OK) || (written != length)) {
                result = FR_DISK_ERR;
                break;
            }
        }
    }
    f_close(&source);
    sync_result = f_sync(&temporary);
    close_result = f_close(&temporary);
    if((result != FR_OK) || (replaced == 0U) ||
       (sync_result != FR_OK) || (close_result != FR_OK)) {
        f_unlink(temp_path);
        return (replaced == 0U) ? TF_ERROR_NOT_FOUND : TF_ERROR_FS;
    }
    f_unlink(backup_path);
    if(f_rename(path, backup_path) != FR_OK) {
        f_unlink(temp_path);
        return TF_ERROR_FS;
    }
    if(f_rename(temp_path, path) != FR_OK) {
        f_rename(backup_path, path);
        f_unlink(temp_path);
        return TF_ERROR_FS;
    }
    f_unlink(backup_path);
    return TF_OK;
}

static uint8_t tf_managed_valid_record(char *line)
{
    char *text = tf_managed_trim(line);
    size_t length = strlen(text);

    if((*text == '\0') || (*text == ';') || (*text == '#')) {
        return 0U;
    }
    if((length >= 2U) && (text[0] == '[') &&
       (text[length - 1U] == ']')) {
        return 0U;
    }
    if(text != line) {
        memmove(line, text, length + 1U);
    }
    return 1U;
}

static TF_Error_t tf_managed_parse_record(const char *record,
                                            float *values,
                                            uint16_t value_capacity,
                                            uint16_t *value_count,
                                            char *strings,
                                            uint16_t string_size,
                                            uint16_t string_capacity,
                                            uint16_t *string_count)
{
    char copy[TF_MANAGED_READ_STRING_SIZE];
    char *value_text;
    char *end;
    float value;

    if(strlen(record) >= sizeof(copy)) {
        return TF_ERROR_OVERFLOW;
    }
    strcpy(copy, record);
    value_text = strchr(copy, '=');
    value_text = (value_text != NULL) ?
                 tf_managed_trim(value_text + 1) : tf_managed_trim(copy);
    value = strtof(value_text, &end);
    end = tf_managed_trim(end);
    if((end != value_text) && (*end == '\0')) {
        if(*value_count >= value_capacity) {
            return TF_ERROR_OVERFLOW;
        }
        values[(*value_count)++] = value;
        return TF_OK;
    }
    if((*string_count >= string_capacity) ||
       (strlen(record) >= string_size)) {
        return TF_ERROR_OVERFLOW;
    }
    strcpy(&strings[(uint32_t)(*string_count) * string_size], record);
    (*string_count)++;
    return TF_OK;
}

static uint8_t tf_managed_resolve_path(TF_ManagedTarget_t *target,
                                       uint8_t folder_rule,
                                       uint8_t file_rule,
                                       TF_ManagedNameBuilder_t folder_builder,
                                       TF_ManagedNameBuilder_t file_builder,
                                       char *folder_path,
                                       char *file_path)
{
    char file_name[TF_MAX_PATH_LENGTH];
    uint32_t folder_sequence = (target != NULL) ?
                               target->folder_sequence : 0UL;
    uint32_t file_sequence = (target != NULL) ?
                             target->file_sequence : 0UL;

    if((target != NULL) && (target->file_path[0] != '\0')) {
        strcpy(folder_path, target->folder_path);
        strcpy(file_path, target->file_path);
        return 1U;
    }
    if((tf_managed_build_name(folder_builder, folder_rule, folder_sequence,
                              folder_path, TF_MAX_PATH_LENGTH) == 0U) ||
       (tf_managed_build_name(file_builder, file_rule, file_sequence,
                              file_name, sizeof(file_name)) == 0U) ||
       (tf_path_join(file_path, TF_MAX_PATH_LENGTH,
                     folder_path, file_name) == 0U)) {
        return 0U;
    }
    return 1U;
}

uint8_t TF_ManagedInit(void)
{
    static DIR root;
    FRESULT result;

    TF_FileEngineCloseAll();
    memset(s_managed_targets, 0, sizeof(s_managed_targets));
    s_managed_ready = 0U;
    if(TF_Init() == 0U) {
        return 0U;
    }
    result = f_mount(0U, &s_file_system);
    if(result != FR_OK) {
        tf_set_fs_error(result);
        return 0U;
    }
    result = f_opendir(&root, "0:/");
    if(result != FR_OK) {
        f_mount(0U, NULL);
        tf_set_fs_error(result);
        return 0U;
    }
    s_managed_ready = 1U;
    s_last_error = TF_OK;
    return 1U;
}

/*
 * 检查文件第一行是否已经是指定表头。
 * 返回1表示表头已存在，返回0表示不存在或文件读取失败。
 */
static uint8_t tf_has_head(const char *path, const char *header)
{
    static FIL file;
    static char line[TF_MANAGED_LINE_SIZE];
    size_t length;

    if((path == NULL) || (header == NULL) || (header[0] == '\0')) {
        return 0U;
    }
    if(f_open(&file, path, FA_OPEN_EXISTING | FA_READ) != FR_OK) {
        return 0U;
    }
    if(f_gets(line, sizeof(line), &file) == NULL) {
        f_close(&file);
        return 0U;
    }
    f_close(&file);

    /* 去掉第一行末尾的回车和换行符后再比较表头。 */
    length = strlen(line);
    while((length > 0U) &&
          ((line[length - 1U] == '\r') || (line[length - 1U] == '\n'))) {
        line[length - 1U] = '\0';
        length--;
    }

    return (strcmp(line, header) == 0) ? 1U : 0U;
}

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
                           const char *header,
                           TF_ManagedNameBuilder_t folder_builder,
                           TF_ManagedNameBuilder_t file_builder)
{
    TF_ManagedTarget_t *target;
    TF_Error_t result;
    char folder_path[TF_MAX_PATH_LENGTH];
    char file_name[TF_MAX_PATH_LENGTH];
    char file_path[TF_MAX_PATH_LENGTH];
    uint16_t file_count;
    uint8_t exists;
    uint8_t need_header = 0U; /* 标记本次写数据前是否需要先写表头 */
    uint32_t line_count;

    if(s_managed_ready == 0U) {
        return TF_ERROR_NOT_READY;
    }
    if((folder_rule == 0U) || (file_rule == 0U) || (mode > 2U) ||
       (data == NULL) || (data_length == 0U) ||
       (folder_builder == NULL) || (file_builder == NULL)) {
        return TF_ERROR_PARAM;
    }
    /* 表头必须能放入底层单行缓冲区，末尾还要预留回车和换行。 */
    if((header != NULL) &&
       (strlen(header) >= (TF_MANAGED_LINE_SIZE - 2U))) {
        return TF_ERROR_OVERFLOW;
    }
    if(time != NULL) {
        s_fat_time_hint = *time;
    }
    target = tf_managed_target_get(folder_rule, max_folders,
                                   max_files_per_folder, file_rule,
                                   max_records_per_file);
    if(target == NULL) {
        return TF_ERROR_FULL;
    }

    if((mode == 1U) || (mode == 2U)) {
        if((tf_managed_resolve_path(target, folder_rule, file_rule,
                                    folder_builder, file_builder,
                                    folder_path, file_path) == 0U) ||
           (tf_managed_make_directories(folder_path) == 0U)) {
            return s_last_error;
        }
        result = (mode == 1U) ?
                 tf_managed_update_key(file_path, section, data, data_length) :
                 tf_managed_write_line(file_path, 0U, data, data_length);
        if(result == TF_OK) {
            strcpy(target->folder_path, folder_path);
            strcpy(target->file_path, file_path);
            if(target->folder_count == 0U) {
                target->folder_count = 1U;
            }
            target->record_count = (mode == 2U) ?
                                   1UL : tf_managed_line_count(file_path);
        }
        s_last_error = result;
        return result;
    }

    for(;;) {
        if(tf_managed_build_name(folder_builder, folder_rule,
                                 target->folder_sequence,
                                 folder_path, sizeof(folder_path)) == 0U) {
            return s_last_error;
        }
        if(strcmp(target->folder_path, folder_path) != 0) {
            if((target->folder_path[0] != '\0') &&
               (target->max_folders != 0U) &&
               (target->folder_count >= target->max_folders)) {
                return TF_ERROR_FULL;
            }
            strcpy(target->folder_path, folder_path);
            target->folder_count++;
            target->file_path[0] = '\0';
            target->file_sequence = 0UL;
            target->record_count = 0UL;
        }
        if(tf_managed_make_directories(folder_path) == 0U) {
            return s_last_error;
        }
        if((target->file_path[0] != '\0') &&
           ((target->max_records == 0UL) ||
            (target->record_count < target->max_records))) {
            strcpy(file_path, target->file_path);
            break;
        }
        if(target->file_path[0] != '\0') {
            target->file_sequence++;
            target->file_path[0] = '\0';
            target->record_count = 0UL;
        }
        if((tf_managed_build_name(file_builder, file_rule,
                                  target->file_sequence,
                                  file_name, sizeof(file_name)) == 0U) ||
           (tf_path_join(file_path, sizeof(file_path),
                         folder_path, file_name) == 0U)) {
            return s_last_error;
        }
        exists = TF_FileExists(file_path);
        if(exists != 0U) {
            line_count = tf_managed_line_count(file_path);

            /*
             * 空文件需要补写表头；已有正确表头时，表头不计入数据条数，
             * 从而保证max_records表示真正的数据记录数量。
             */
            if((header != NULL) && (header[0] != '\0')) {
                if(line_count == 0UL) {
                    need_header = 1U;
                } else if(tf_has_head(file_path, header) != 0U) {
                    line_count--;
                }
            }
            target->record_count = line_count;
            if((target->max_records != 0UL) &&
               (target->record_count >= target->max_records)) {
                target->file_sequence++;
                continue;
            }
        } else {
            file_count = tf_directory_file_count(folder_path);
            if((target->max_files != 0U) &&
               (file_count >= target->max_files)) {
                if((target->max_folders == 0U) ||
                   (target->folder_count < target->max_folders)) {
                    target->folder_sequence++;
                    target->file_sequence = 0UL;
                    target->record_count = 0UL;
                    target->file_path[0] = '\0';
                    continue;
                }
                return TF_ERROR_FULL;
            }
            /* 文件尚不存在，新建后必须先写入调用者指定的表头。 */
            if((header != NULL) && (header[0] != '\0')) {
                need_header = 1U;
            }
        }
        strcpy(target->file_path, file_path);
        break;
    }
    /* 新文件第一次写数据前先写表头，表头不增加record_count。 */
    if(need_header != 0U) {
        result = tf_managed_write_line(file_path, 1U,
                                       (const uint8_t *)header,
                                       (uint16_t)strlen(header));
        if(result != TF_OK) {
            s_last_error = result;
            return result;
        }
    }

    /* 表头处理完成后，再追加本次真正的数据记录。 */
    result = tf_managed_write_line(file_path, 1U, data, data_length);
    if(result == TF_OK) {
        target->record_count++;
    }
    s_last_error = result;
    return result;
}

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
                          uint16_t *selected_count)
{
    static FIL file;
    static char line[TF_MANAGED_LINE_SIZE];
    TF_ManagedTarget_t *target;
    TF_Error_t result;
    char folder_path[TF_MAX_PATH_LENGTH];
    char file_path[TF_MAX_PATH_LENGTH];
    uint32_t total = 0UL;
    uint16_t selected;
    uint16_t start;
    uint16_t index;
    FRESULT open_result;

    if(s_managed_ready == 0U) {
        return TF_ERROR_NOT_READY;
    }
    if((folder_rule == 0U) || (file_rule == 0U) || (mode > 1U) ||
       (record_count == 0U) || (record_count > TF_MANAGED_READ_MAX) ||
       (folder_builder == NULL) || (file_builder == NULL) ||
       (values == NULL) || (value_count == NULL) ||
       (strings == NULL) || (string_count == NULL) ||
       (selected_count == NULL) ||
       (string_size > TF_MANAGED_READ_STRING_SIZE) ||
       (string_size == 0U)) {
        return TF_ERROR_PARAM;
    }
    *value_count = 0U;
    *string_count = 0U;
    *selected_count = 0U;
    memset(values, 0, (uint32_t)value_capacity * sizeof(float));
    memset(strings, 0, (uint32_t)string_capacity * string_size);
    memset(s_managed_read_ring, 0, sizeof(s_managed_read_ring));

    target = tf_managed_target_find(folder_rule, file_rule);
    if(tf_managed_resolve_path(target, folder_rule, file_rule,
                               folder_builder, file_builder,
                               folder_path, file_path) == 0U) {
        return s_last_error;
    }
    open_result = f_open(&file, file_path, FA_OPEN_EXISTING | FA_READ);
    if(open_result != FR_OK) {
        return TF_ERROR_NOT_FOUND;
    }
    while(f_gets(line, sizeof(line), &file) != NULL) {
        if(tf_managed_valid_record(line) == 0U) {
            continue;
        }
        if(strlen(line) >= TF_MANAGED_READ_STRING_SIZE) {
            f_close(&file);
            return TF_ERROR_OVERFLOW;
        }
        if(mode == 0U) {
            if(total >= record_count) {
                break;
            }
            strcpy(s_managed_read_ring[total], line);
        } else {
            strcpy(s_managed_read_ring[total % record_count], line);
        }
        total++;
    }
    f_close(&file);

    selected = (uint16_t)((total < record_count) ? total : record_count);
    start = ((mode == 1U) && (total > record_count)) ?
            (uint16_t)(total % record_count) : 0U;
    for(index = 0U; index < selected; index++) {
        uint16_t ring_index = (uint16_t)((start + index) % record_count);
        result = tf_managed_parse_record(s_managed_read_ring[ring_index],
                                         values, value_capacity, value_count,
                                         strings, string_size,
                                         string_capacity, string_count);
        if(result != TF_OK) {
            return result;
        }
    }
    *selected_count = selected;
    s_last_error = TF_OK;
    return TF_OK;
}

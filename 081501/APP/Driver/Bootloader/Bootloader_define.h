#ifndef BOOTLOADER_DEFINE_H
#define BOOTLOADER_DEFINE_H

#include <stdint.h>

#define BL_FLASH_BASE_ADDR       0x08000000UL
#define BL_FLASH_TOTAL_SIZE      0x00080000UL
#define BL_FLASH_END_ADDR        0x0807FFFFUL
#define BL_FLASH_PAGE_SIZE       0x00001000UL

#define BL_BOOT_START_ADDR       0x08000000UL //64KB bootloader
#define BL_BOOT_SIZE             0x00010000UL

#define BL_PARAM_START_ADDR      0x08010000UL	//4KB
#define BL_PARAM_SIZE            0x00001000UL

#define BL_APP_START_ADDR        0x08011000UL	//128KB
#define BL_APP_SIZE              0x00020000UL

#define BL_BACKUP_START_ADDR     0x08031000UL	//128KB
#define BL_BACKUP_SIZE           0x00020000UL

#define BL_STAGING_START_ADDR    0x08051000UL	//128KB
#define BL_STAGING_SIZE          0x00020000UL

//魔数头
#define BL_PACKAGE_MAGIC_SIZE       4U
#define BL_PACKAGE_MAGIC_BYTE0      0x5AU
#define BL_PACKAGE_MAGIC_BYTE1      0xA5U
#define BL_PACKAGE_MAGIC_BYTE2      0xC3U
#define BL_PACKAGE_MAGIC_BYTE3      0x3CU

//Bootloader启动等待时间 
#define BL_NORMAL_WAIT_MS          5000UL
#define BL_UPDATE_WAIT_MS          10000UL

//队伍编号
#define TEAM_ID           "2026343469"

#endif

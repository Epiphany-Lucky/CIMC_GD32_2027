#ifndef __APP_Bootloader_H
#define __APP_Bootloader_H

#include "HeaderFiles.h"
void Boot_Task(void);
void Boot_Update(void);
void Boot_Rollback_Process(void);//收到手动回滚请求时校验备份并恢复APP
bool Boot_Rollback_BackupCurrent(void);//升级安装前保存当前有效APP，供0x9999恢复

#endif

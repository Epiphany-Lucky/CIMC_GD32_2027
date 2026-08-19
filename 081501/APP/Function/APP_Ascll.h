#ifndef __APP_ASCLL_H
#define __APP_ASCLL_H

#include "HeaderFiles.h"

#define AC_COMMAND_GET_DEVICE_ID "get_device_id" //2025国赛明文：读取设备ID
#define AC_COMMAND_SET_DEVICE_ID "set_device_id" //2025国赛明文：设置设备ID，参数格式0x0001
#define AC_COMMAND_GET_RTC "get_RTC" //2025国赛明文：读取RTC时间
#define AC_COMMAND_SET_RTC "set_RTC" //2025国赛明文：设置RTC时间，参数格式YYYY-MM-DD hh:mm:ss
#define AC_COMMAND_SET_RATIO "set_ratio" //2025国赛明文：批量设置通道变比，原题使用set_ratio:ch0=...格式
#define AC_COMMAND_GET_RATIO "get_ratio" //2025国赛明文：批量读取通道变比
#define AC_COMMAND_GET_DATA "get_data" //2025国赛明文：单次读取通道数据
#define AC_COMMAND_START_SAMPLE "start_sample" //2025国赛明文：启动连续采集上报
#define AC_COMMAND_STOP_SAMPLE "stop_sample" //2025国赛明文：停止连续采集上报
#define AC_COMMAND_SET_LIMIT "set_limit" //2025国赛明文：批量设置通道阈值，原题使用set_limit:ch0=...格式
#define AC_COMMAND_GET_LIMIT "get_limit" //2025国赛明文：批量读取通道阈值
#define AC_COMMAND_SET_INTERVAL "set_interval" //2025国赛明文：设置连续采集间隔，单位毫秒

#define AC_COMMAND_FIND "find" //2026初赛字符串等价入口：寻找设备
#define AC_COMMAND_REBOOT "reboot" //2026初赛字符串等价入口：设备重启
#define AC_COMMAND_FACTORY_RESET "factory_reset" //2026初赛字符串等价入口：恢复默认参数并重启
#define AC_COMMAND_GET_DEVICE_INFO "get_device_info" //2026初赛字符串等价入口：查询设备ID、波特率、版本和就绪状态
#define AC_COMMAND_GET_VERSION "get_version" //2026初赛字符串等价入口：查询固件版本
#define AC_COMMAND_GET_TIME "get_time" //2026初赛字符串等价入口：查询Unix时间戳
#define AC_COMMAND_SET_TIME "set_time" //2026初赛字符串等价入口：使用Unix时间戳设置RTC
#define AC_COMMAND_GET_BAUD "get_baud" //2026初赛字符串等价入口：查询波特率代码和实际波特率
#define AC_COMMAND_SET_BAUD "set_baud" //2026初赛字符串等价入口：设置0x11～0x14或4800～115200
#define AC_COMMAND_GET_CHANNEL "get_channel" //六路单通道采集入口，参数为0～5
#define AC_COMMAND_GET_REPORT "get_report" //查询初赛自动上报周期代码
#define AC_COMMAND_SET_REPORT "set_report" //设置初赛自动上报周期代码1、2或3
#define AC_COMMAND_GET_DAC "get_dac" //查询当前12位DAC设定值
#define AC_COMMAND_SET_DAC "set_dac" //设置12位DAC输出值0～4095
#define AC_COMMAND_GET_INTERVAL "get_interval" //查询明文连续采集间隔，单位毫秒
#define AC_COMMAND_SLEEP "sleep" //2026初赛字符串等价入口：应答完成后进入休眠
#define AC_COMMAND_UPDATE_REQUEST "update_request" //2026初赛字符串等价入口：请求进入Bootloader
#define AC_COMMAND_UPDATE_PREPARE "update_prepare" //预留固件升级准备入口，实际收包由Bootloader处理
#define AC_COMMAND_UPDATE_EXECUTE "update_execute" //预留固件升级执行入口，实际安装由Bootloader处理
#define AC_COMMAND_GET_ALARM_MODE "get_alarm_mode" //查询报警模式1或2
#define AC_COMMAND_SET_ALARM_MODE "set_alarm_mode" //设置报警模式1或2
#define AC_COMMAND_GET_ALARM_STATUS "get_alarm_status" //查询六路当前报警状态
#define AC_COMMAND_READ_ALARM "read_alarm" //读取最近十条报警记录
#define AC_COMMAND_CLEAR_ALARM "clear_alarm" //清空报警记录
#define AC_COMMAND_READ_LOG "read_log" //兼容初赛操作日志读取入口，当前复用报警记录
#define AC_COMMAND_CLEAR_LOG "clear_log" //兼容初赛操作日志清除入口，当前复用报警记录
#define AC_COMMAND_ROLLBACK "rollback" //请求Bootloader恢复最近保存的有效APP备份

#define AC_CHANNEL_COUNT 6U //当前明文字符串统一处理并上报全部六路通道
#define AC_LEGACY_CHANNEL_COUNT 3U //兼容2025国赛只使用CH0、CH1、CH2的旧命令
#define AC_CHANNEL_CH0 0U //当前工程把去年明文CH0映射到统一六通道的电流通道
#define AC_CHANNEL_CH1 1U //当前工程把去年明文CH1映射到统一六通道的采样板电压1
#define AC_CHANNEL_CH2 2U //当前工程把去年明文CH2映射到统一六通道的采样板电压2
#define AC_CHANNEL_CH3 3U //当前明文CH3映射到GD板滑动变阻器ADC换算电压
#define AC_CHANNEL_CH4 4U //当前明文CH4映射到GD板DAC回采ADC换算电压
#define AC_CHANNEL_CH5 5U //当前明文CH5映射到预留通道，当前数据源为PT100
#define AC_INTERVAL_DEFAULT_MS 1000UL //连续采集默认间隔，现场要求不同只改此宏
#define AC_INTERVAL_MIN_MS 10UL //允许设置的最小采集间隔，避免零间隔占满串口
#define AC_INTERVAL_MAX_MS 3600000UL //允许设置的最大采集间隔，当前为1小时

#define AC_EXTER_NOT_HANDLED 0U //AC_Exter没有处理当前正式赛新增明文命令
#define AC_EXTER_HANDLED 1U //AC_Exter已经处理当前正式赛新增明文命令

extern uint8_t ac_auto_sample;//明文连续采集上报使能状态
extern uint32_t ac_interval_ms;//明文连续采集上报间隔，单位毫秒
extern uint32_t ac_last_sample_ms;//上一次明文连续采集上报的系统毫秒值

void APP_Ascll_Init(void);//初始化去年国赛明文业务的采样间隔和运行状态
void AC_Task(void);//处理已解析明文命令并维护连续采集上报
uint8_t AC_Exter(void);//正式比赛出现新增明文命令时只在这里增加判断，处理成功返回1

#endif

#ifndef __APP_TASK_H
#define __APP_TASK_H

#include "HeaderFiles.h"
#include "boot_param.h"
// 系统管理类
#define BW_COMMAND_REBOOT        0x0101U // 设备重启
#define BW_COMMAND_FACTORY_RESET 0x0102U // 恢复出厂设置，成功应答发送完成后重启
#define BW_COMMAND_DEVICE_INFO   0x0103U // 预留不考察
#define BW_COMMAND_GET_VERSION   0x0104U // 查询四字节固件版本
#define BW_COMMAND_SET_TIME      0x0105U // 设置32位时间戳
#define BW_COMMAND_GET_TIME      0x0106U // 查询32位时间戳
#define BW_COMMAND_GET_DEVICE_ID 0x0111U // 查询16位设备ID
#define BW_COMMAND_GET_BAUD      0x0112U // 查询当前波特率代码
#define BW_COMMAND_SET_DEVICE_ID 0x01A1U // 设置16位设备ID并掉电保存
#define BW_COMMAND_SET_BAUD      0x01A2U // 设置波特率代码并在应答后切换串口
// 数据类
#define BW_COMMAND_GET_CHANNEL_ALL           0x0200U // 废弃

#define BW_COMMAND_GET_CURRENT               0x0203U // 查询CH2电流信号
#define BW_COMMAND_GET_SAMPLE_VOLTAGE1       0x0201U // 查询CH0第二路电压信号
#define BW_COMMAND_GET_SAMPLE_VOLTAGE2       0x0202U // 查询CH1第一路电压信号

#define BW_COMMAND_GET_RATIO_ALL             0x0240U 

#define BW_COMMAND_SET_RATIO_CURRENT         0x0243U // 设置CH2电压变比
#define BW_COMMAND_SET_RATIO_SAMPLE_VOLTAGE1 0x0241U // 设置Ch0电流变比
#define BW_COMMAND_SET_RATIO_SAMPLE_VOLTAGE2 0x0242U // 设置ch1电压变比
#define BW_COMMAND_SET_REPORT                0x0261U // 设置自动上报周期代码

// 控制类
#define BW_COMMAND_SET_DAC    0x0301U // 设置12位DAC输出值
#define BW_COMMAND_AUTO_START 0x0302U // 启动定时自动上报
#define BW_COMMAND_AUTO_STOP  0x0303U // 停止定时自动上报
#define BW_COMMAND_SLEEP      0x03AAU // 进入休眠模式

// 参数配置类
#define BW_COMMAND_GET_LIMIT_ALL             0x0400U // 按固定顺序查询全部六路报警阈值float
#define BW_COMMAND_GET_LIMIT_SAMPLE_VOLTAGE1 0x0401U // 查询第1路采样板电压1报警阈值
#define BW_COMMAND_GET_LIMIT_SAMPLE_VOLTAGE2 0x0402U // 查询第2路采样板电压2报警阈值
#define BW_COMMAND_GET_LIMIT_CURRENT         0x0403U // 查询第0路电流报警阈值

#define BW_COMMAND_SET_LIMIT_SAMPLE_VOLTAGE1 0x0411U // 设置第1路采样板电压1报警阈值
#define BW_COMMAND_SET_LIMIT_SAMPLE_VOLTAGE2 0x0412U // 设置第2路采样板电压2报警阈值
#define BW_COMMAND_SET_LIMIT_CURRENT         0x0413U // 设置第0路电流报警阈值


// 系统升级类
#define BW_COMMAND_UPDATE_REQUEST   0x0501U // 请求进入Bootloader升级
#define BW_COMMAND_UPDATE_PREPARE   0x0502U // 预留固件数据包准备命令，由Bootloader阶段执行
#define BW_COMMAND_UPDATE_EXECUTE   0x0503U // 预留固件升级执行命令，由Bootloader阶段执行
#define BW_COMMAND_ROLLBACK         0x0504U // 请求Bootloader把最近保存的有效APP备份恢复到运行区
#define BW_COMMAND_GET_BTVERSION    0x0505U // 查询备份版本信息

#define BW_COMMAND_ALARM_MODE       0x0601U // 设置报警工作模式
#define BW_COMMAND_ALARM_READ       0x0602U // 读取最近报警记录
#define BW_COMMAND_ALARM_CLEAR      0x0603U // 清空报警记录
#define BW_COMMAND_LOG_READ         0x0604U // 查询操作日志，赛前提供兼容入口
#define BW_COMMAND_LOG_CLEAR        0x0605U // 清空操作日志，赛前提供兼容入口
#define BW_COMMAND_GET_ALARM_STATUS 0x0606U // 断线检测
#define BW_COMMAND_HEARTBEAT        0x8888U // 设备心跳上报命令字

#define BW_COMMAND_FIND             0xFFFFU // 上位机广播寻找设备

#define BW_VERSION_MAJOR            20U  // 固件主版本号
#define BW_VERSION_MINOR            01U  // 固件次版本号
#define BW_VERSION_PATCH            00U  // 固件修订版本号
#define BW_VERSION_BUILD            00U  // 固件编译版本号
#define BW_RESET_DELAY_MS           20U  // 成功应答发送完成后执行复位前的延迟
#define BW_SLEEP_SECONDS            10U  // 初赛休眠持续时间
#define BW_ALARM_SCAN_MS            100U // 报警检测轮询周期
#define BW_ALARM_RECORD_MAX         20U  // Flash循环保存的报警记录最大数量

#define BW_CHANNEL_COUNT            3U // 报文与Modbus统一使用六路测量通道
#define BW_CHANNEL_CURRENT          2U // 第2路：自制采样板电流
#define BW_CHANNEL_SAMPLE_VOLTAGE1  0U // 第0路：自制采样板电压1
#define BW_CHANNEL_SAMPLE_VOLTAGE2  1U // 第1路：自制采样板电压2

#define BW_CHANNEL_GD_SLIDER        3U // 第3路：GD板滑动变阻器ADC换算电压
#define BW_CHANNEL_GD_DAC           4U // 第4路：GD板DAC回采ADC换算电压
#define BW_CHANNEL_AUXILIARY        5U // 第5路：预留测量通道，当前接PT100温度

#define BW_SOURCE_CURRENT           inad3344_data.current.calibrated        // INAAD3344 calibrated current in mA
#define BW_SOURCE_SAMPLE_VOLTAGE1   inad3344_data.voltage_1.calibrated      // INAAD3344 calibrated voltage 1 in V
#define BW_SOURCE_SAMPLE_VOLTAGE2   inad3344_data.voltage_2.calibrated      // INAAD3344 calibrated voltage 2 in V

#define BW_SOURCE_GD_SLIDER         ((float)adc_value * 3.3f / 4095.0f)     // 第3路GD板滑动变阻器ADC原始换算值
#define BW_SOURCE_GD_DAC            ((float)adc_pc1_value * 3.3f / 4095.0f) // 第4路GD板DAC回采ADC原始换算值
#define BW_SOURCE_AUXILIARY         PT100_temp                              // 第5路当前使用轮询得到的PT100温度，正式题可只改此宏

#define BW_EXTER_NOT_HANDLED        0U // BW_Exter没有处理当前正式赛新增命令
#define BW_EXTER_HANDLED            1U // BW_Exter已经组装当前正式赛新增命令的回复

typedef struct
{
    float channel[BW_CHANNEL_COUNT]; // 六路实时值，顺序必须与Modbus六通道完全一致
    float ratio[BW_CHANNEL_COUNT];   // 六路测量变比，报文与Modbus共同读写
    float limit[BW_CHANNEL_COUNT];   // 六路报警阈值，报文与Modbus共同读写
    uint8_t alarm[BW_CHANNEL_COUNT]; // 六路当前报警状态，报文与Modbus共同读取
} BW_ChannelData_t;                  // 自定义报文和Modbus共用的六通道业务数据

extern uint32_t bw_boot_ms;              // 本次上电完成初始化时的系统毫秒值
extern uint8_t bw_ready;                 // 自定义报文应用层完成初始化标志
extern uint8_t bw_heartbeat_sent;        // 本次上电一次性心跳已经发送标志
extern uint8_t bw_reboot_pending;        // 等待成功应答发送完成后软件复位
extern uint8_t bw_baud_code;             // 当前波特率代码：0x11/12/13/14
extern uint8_t bw_data_bits;             // 0=7位，1=8位
extern uint8_t bw_stop_bits;             // 1或2位停止位
extern uint8_t bw_parity;                // 0无、1奇、2偶
extern BW_ChannelData_t bw_channel_data; // 报文与Modbus共用的六通道实时值、变比、阈值和报警状态
extern uint16_t bw_dac_value;            // 当前12位DAC输出设定值
extern uint8_t bw_auto_report;           // 自动上报使能状态
extern uint8_t bw_report_code;           // 自动上报周期代码：1/2/3
extern uint32_t bw_last_report_ms;       // 上一次自动上报时间
extern uint8_t bw_alarm_index;           // 当前最新一条报警记录编号
extern uint8_t bw_alarm_total;           // 当前有效报警记录总数
extern uint8_t bw_alarm_mode;            // 报警工作模式
extern uint32_t bw_last_alarm_ms;        // 上一次报警扫描时间
extern uint8_t bw_sleep_pending;         // 等待进入休眠标志
extern uint8_t bw_baud_pending;          // 等待切换USART1波特率标志
extern uint32_t bw_pending_baudrate;     // 应答发送完成后使用的新波特率
extern uint8_t bw_update_pending;        // 等待写入升级请求并进入Bootloader标志
extern uint8_t current_flag;

void APP_Task_Init(void);           // 初始化自定义报文业务参数、报警记录、设备ID和周期任务状态
void BW_Task(void);                 // 处理已解析自定义报文并维护心跳、上报、报警、升级、休眠和延迟复位
uint8_t BW_Exter(void);             // 正式比赛出现新增命令时只在这里增加case，处理成功返回1
uint32_t bw_get_baudrate(void);     // 读取Flash保存的实际串口波特率
uint32_t bw_get_time(void);         // 读取RTC并转换为Unix时间戳
void bw_set_time(uint32_t seconds); // 把Unix时间戳转换后写入RTC
void BW_Config_Save(void);          // 保存变比、阈值和DAC参数
void BW_Channel_Refresh(void);      // 按固定六通道顺序刷新实时值，Modbus和报文均调用此函数
void BW_Alarm_Refresh(void);        // 立即根据六路实时值和阈值刷新报警状态
void BW_Alarm_SaveHead(void);       // 保存报警记录编号、总数和工作模式

void app_external_adc_init(void);        // 初始化外部采样硬件，保留现有硬件队友接口
float app_external_adc_read_pt100(void); // 读取外部PT100温度，保留现有硬件队友接口

#endif

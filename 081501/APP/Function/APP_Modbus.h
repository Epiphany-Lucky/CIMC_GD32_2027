#ifndef __APP_MODBUS_H
#define __APP_MODBUS_H
#include "HeaderFiles.h"
#define APP_MD_SLAVE_ADDRESS_DEFAULT 1U //赛前默认Modbus从机地址，正式题指定其他地址时只改这里
#define APP_MD_WORD_ORDER MD_WORD_AB_CD //32位数据默认高16位寄存器在前，赛题要求相反时改为MD_WORD_CD_AB
#define APP_MD_VERSION_MAJOR 2U //固件主版本号
#define APP_MD_VERSION_MINOR 0U //固件次版本号
#define APP_MD_VERSION_PATCH 1U //固件修订版本号
#define APP_MD_VERSION_BUILD 0U //固件编译版本号
#define APP_MD_SLEEP_SECONDS_DEFAULT 10U //默认休眠持续时间，单位秒
#define APP_MD_HEARTBEAT_SECONDS_DEFAULT 0U //默认心跳周期，0表示只保留当前初赛的一次性心跳逻辑
#define APP_MD_ALARM_SCAN_MS_DEFAULT 100U //默认报警扫描周期，单位毫秒
#define APP_MD_CHANNEL_MASK_DEFAULT 0x003FU //默认启用全部六路测量通道

//输入寄存器
#define APP_MD_CHANNEL_COUNT 6U //内部业务仍保留六路
#define APP_MD_EXPOSED_CHANNEL_COUNT 3U //决赛HMI定义CH0、CH1、CH2三路

#define APP_MD_IR_YEAR 0U
#define APP_MD_IR_MONTH 1U
#define APP_MD_IR_DAY 2U
#define APP_MD_IR_HOUR 3U
#define APP_MD_IR_MINUTE 4U
#define APP_MD_IR_SECOND 5U
#define APP_MD_IR_CH0 6U //CH0外部电压采样电路1，占用6～7
#define APP_MD_IR_CH1 8U //CH1外部电压采样电路2，占用8～9
#define APP_MD_IR_CH2 10U //CH2外部电流采样电路，占用10～11
#define APP_MD_IR_SAMPLE_VOLTAGE1 APP_MD_IR_CH0
#define APP_MD_IR_SAMPLE_VOLTAGE2 APP_MD_IR_CH1
#define APP_MD_IR_CURRENT APP_MD_IR_CH2
#define APP_MD_IR_GD_SLIDER_VOLTAGE 28U
#define APP_MD_IR_GD_DAC_VOLTAGE 30U
#define APP_MD_IR_AUXILIARY 172U

#define APP_MD_IR_TIME 12U //输入寄存器12～13：当前设备时间uint32_t
#define APP_MD_IR_UPTIME 14U //输入寄存器14～15：设备本次运行时间uint32_t
#define APP_MD_IR_DEVICE_ID 16U //输入寄存器16：当前设备ID
#define APP_MD_IR_BAUD_CODE 17U //输入寄存器17：当前波特率代码
#define APP_MD_IR_VERSION01 18U //输入寄存器18：主版本号和次版本号
#define APP_MD_IR_VERSION23 19U //输入寄存器19：修订版本号和编译版本号
#define APP_MD_IR_ALARM_TOTAL 20U //输入寄存器20：当前保存的报警记录总数
#define APP_MD_IR_ALARM_INDEX 21U //输入寄存器21：最新一条报警记录编号
#define APP_MD_IR_DEVICE_STATE 22U //输入寄存器22：设备运行状态代码
#define APP_MD_IR_LAST_ERROR 23U //输入寄存器23：设备最近一次错误代码
#define APP_MD_IR_REPORT_STATE 24U //输入寄存器24：自动上报状态
#define APP_MD_IR_UPDATE_STATE 25U //输入寄存器25：固件升级状态
#define APP_MD_IR_RESET_REASON 26U //输入寄存器26：最近一次复位原因
#define APP_MD_IR_SLAVE_ADDRESS 27U //输入寄存器27：当前Modbus从机地址1～247
//报警记录起始地址 = APP_MD_IR_ALARM_RECORD_BASE + 记录编号 * APP_MD_IR_ALARM_RECORD_STRIDE
#define APP_MD_IR_ALARM_RECORD_BASE 32U //报警记录在输入寄存器中的起始地址
#define APP_MD_IR_ALARM_RECORD_COUNT 20U //最多预留20条报警记录
#define APP_MD_IR_ALARM_RECORD_STRIDE 7U //每条报警记录占用7个连续寄存器
#define APP_MD_IR_ALARM_TIME_OFFSET 0U //记录内偏移0～1：报警时间uint32_t
#define APP_MD_IR_ALARM_CHANNEL_OFFSET 2U //记录内偏移2：发生报警的通道号
#define APP_MD_IR_ALARM_LIMIT_OFFSET 3U //记录内偏移3～4：报警阈值float
#define APP_MD_IR_ALARM_VALUE_OFFSET 5U //记录内偏移5～6：报警发生时的测量值float
#define APP_MD_INPUT_USED_COUNT 172U //当前应用规划输入寄存器地址0～171

//保持寄存器，保存主站可以读取和修改的设备参数
#define APP_MD_HR_RATIO_CURRENT 0x0034U //用户定值+4：CH2变比float
#define APP_MD_HR_RATIO_SAMPLE_VOLTAGE1 0x0030U //用户定值+0：CH0变比float
#define APP_MD_HR_RATIO_SAMPLE_VOLTAGE2 0x0032U //用户定值+2：CH1变比float
#define APP_MD_HR_RATIO_GD_SLIDER 6U //保持寄存器6～7：滑动变阻器通道变比float
#define APP_MD_HR_RATIO_GD_DAC 8U //保持寄存器8～9：DAC回读通道变比float
#define APP_MD_HR_RATIO_AUXILIARY 10U //保持寄存器10～11：辅助通道变比float

#define APP_MD_HR_LIMIT_CURRENT 0x003AU //用户定值+10：CH2上限阈值float
#define APP_MD_HR_LIMIT_SAMPLE_VOLTAGE1 0x0036U //用户定值+6：CH0上限阈值float
#define APP_MD_HR_LIMIT_SAMPLE_VOLTAGE2 0x0038U //用户定值+8：CH1上限阈值float
#define APP_MD_HR_LIMIT_GD_SLIDER 18U //保持寄存器18～19：滑动变阻器报警阈值float
#define APP_MD_HR_LIMIT_GD_DAC 20U //保持寄存器20～21：DAC回读报警阈值float
#define APP_MD_HR_LIMIT_AUXILIARY 22U //保持寄存器22～23：辅助通道报警阈值float

#define APP_MD_HR_REPORT_CODE 24U //保持寄存器24：自动上报周期代码
#define APP_MD_HR_DAC_VALUE 25U //保持寄存器25：DAC输出值0～4095
#define APP_MD_HR_ALARM_MODE 26U //保持寄存器26：报警工作模式
#define APP_MD_HR_DEVICE_ID 27U //保持寄存器27：初赛自定义报文设备ID
#define APP_MD_HR_SLAVE_ADDRESS 0x0010U //通讯参数+0：Modbus从机地址1～247
#define APP_MD_HR_BAUD_CODE 0x0011U //通讯参数+1：0=4800、1=9600、2=19200
#define APP_MD_HR_DATA_BITS 0x0012U //通讯参数+2：0=7位、1=8位
#define APP_MD_HR_STOP_BITS 0x0013U //通讯参数+3：1=1位、2=2位
#define APP_MD_HR_PARITY 0x0014U //通讯参数+4：0=无、1=奇、2=偶
#define APP_MD_HR_TIME 30U //保持寄存器30～31：设备时间uint32_t
#define APP_MD_HR_SLEEP_SECONDS 32U //保持寄存器32：休眠持续时间，单位秒
#define APP_MD_HR_HEARTBEAT_SECONDS 33U //保持寄存器33：心跳周期，单位秒
#define APP_MD_HR_CHANNEL_ENABLE_MASK 34U //保持寄存器34：六路测量通道使能位
#define APP_MD_HR_ALARM_ENABLE_MASK 35U //保持寄存器35：六路报警检测使能位
#define APP_MD_HR_ALARM_SCAN_MS 36U //保持寄存器36：报警扫描周期，单位毫秒
#define APP_MD_HR_REPORT_DATA_MASK 37U //保持寄存器37：自动上报包含哪些通道
#define APP_MD_HR_RESERVED_BASE 38U //保持寄存器38开始：正式比赛新增参数预留区
#define APP_MD_HR_RESERVED_COUNT 26U //保持寄存器38～63共预留26个寄存器
#define APP_MD_HOLDING_USED_COUNT 64U //当前应用规划保持寄存器地址0～63

//线圈，保存主站可以读取和修改的开关状态或动作命令
#define APP_MD_COIL_AUTO_REPORT_ENABLE 0U //线圈0：启动或停止自动上报
#define APP_MD_COIL_HEARTBEAT_ENABLE 1U //线圈1：启用或停止心跳
#define APP_MD_COIL_ALARM_ENABLE 2U //线圈2：启用或停止报警检测
#define APP_MD_COIL_REPORT_ONCE 3U //线圈3：写1立即上报一次，动作后自动清0
#define APP_MD_COIL_IDENTIFY_DEVICE 4U //线圈4：写1执行寻找设备提示，动作后自动清0

#define APP_MD_COIL_CLEAR_ALARM0 5U //线圈5：写1清除第0路报警，动作后自动清0
#define APP_MD_COIL_CLEAR_ALARM1 6U //线圈6：写1清除第1路报警，动作后自动清0
#define APP_MD_COIL_CLEAR_ALARM2 7U //线圈7：写1清除第2路报警，动作后自动清0
#define APP_MD_COIL_CLEAR_ALARM3 8U //线圈8：写1清除第3路报警，动作后自动清0
#define APP_MD_COIL_CLEAR_ALARM4 9U //线圈9：写1清除第4路报警，动作后自动清0
#define APP_MD_COIL_CLEAR_ALARM5 10U //线圈10：写1清除第5路报警，动作后自动清0

#define APP_MD_COIL_CLEAR_ALL_ALARMS 11U //线圈11：写1清除六路当前报警状态
#define APP_MD_COIL_CLEAR_ALARM_LOG 12U //线圈12：写1清除Flash中的报警记录
#define APP_MD_COIL_REBOOT 13U //线圈13：写1请求设备重启
#define APP_MD_COIL_FACTORY_RESET 14U //线圈14：写1恢复出厂参数
#define APP_MD_COIL_UPDATE_REQUEST 15U //线圈15：写1请求进入Bootloader升级
#define APP_MD_COIL_SLEEP_REQUEST 16U //线圈16：写1请求进入休眠
#define APP_MD_COIL_SAVE_CONFIG 17U //线圈17：写1立即保存参数到Flash
#define APP_MD_COIL_SAMPLING_ENABLE 18U //线圈18：启用或停止数据采集
#define APP_MD_COIL_DAC_ENABLE 19U //线圈19：启用或关闭DAC输出
#define APP_MD_COIL_RESERVED_BASE 20U //线圈20开始：正式比赛新增动作预留区
#define APP_MD_COIL_RESERVED_COUNT 12U //线圈20～31共预留12位
#define APP_MD_COIL_USED_COUNT 32U //当前应用规划线圈地址0～31

//离散输入，保存主站只能读取的0或1状态

#define APP_MD_DI_ALARM0 0U //离散输入0：第0路当前报警状态
#define APP_MD_DI_ALARM1 1U //离散输入1：第1路当前报警状态
#define APP_MD_DI_ALARM2 2U //离散输入2：第2路当前报警状态
#define APP_MD_DI_ALARM3 3U //离散输入3：第3路当前报警状态
#define APP_MD_DI_ALARM4 4U //离散输入4：第4路当前报警状态
#define APP_MD_DI_ALARM5 5U //离散输入5：第5路当前报警状态

#define APP_MD_DI_DEVICE_RUNNING 6U //离散输入6：设备正在正常运行
#define APP_MD_DI_AUTO_REPORT_ACTIVE 7U //离散输入7：自动上报已经启用
#define APP_MD_DI_HEARTBEAT_ACTIVE 8U //离散输入8：心跳已经启用
#define APP_MD_DI_SAMPLING_READY 9U //离散输入9：测量数据已经准备完成
#define APP_MD_DI_UPDATE_PENDING 10U //离散输入10：固件升级请求等待执行
#define APP_MD_DI_SLEEPING 11U //离散输入11：设备处于或准备进入休眠
#define APP_MD_DI_FLASH_READY 12U //离散输入12：Flash工作正常
#define APP_MD_DI_CONFIG_SAVED 13U //离散输入13：当前参数已经保存
#define APP_MD_DI_HARDWARE_FAULT 14U //离散输入14：检测到硬件故障
#define APP_MD_DI_COMMUNICATION_ACTIVE 15U //离散输入15：近期收到过有效通信
#define APP_MD_DI_RESERVED_BASE 16U //离散输入16开始：正式比赛新增状态预留区
#define APP_MD_DI_RESERVED_COUNT 16U //离散输入16～31共预留16位
#define APP_MD_DISCRETE_USED_COUNT 32U //当前应用规划离散输入地址0～31

typedef struct
{
    uint32_t time;//报警发生时间
    uint16_t channel;//发生报警的通道号
    float limit;//报警发生时的阈值
    float value;//报警发生时的测量值
} MD_AlarmRecord_t;//一条Modbus报警记录

typedef struct
{
    float channel[APP_MD_CHANNEL_COUNT];//六路实时测量值
    float ratio[APP_MD_CHANNEL_COUNT];//六路变比
    float limit[APP_MD_CHANNEL_COUNT];//六路报警阈值
    uint8_t alarm[APP_MD_CHANNEL_COUNT];//六路当前报警状态
    uint32_t time;//当前设备时间
    uint32_t uptime;//设备本次运行时间
    uint16_t device_id;//初赛自定义报文设备ID
    uint16_t slave_address;//Modbus从机地址
    uint16_t baud_code;//当前波特率代码
    uint16_t data_bits;//0=7位，1=8位
    uint16_t stop_bits;//1或2位停止位
    uint16_t parity;//0无、1奇、2偶
    uint16_t year;
    uint16_t month;
    uint16_t day;
    uint16_t hour;
    uint16_t minute;
    uint16_t second;
    uint16_t dac_value;//DAC输出值
    uint16_t report_code;//自动上报周期代码
    uint16_t alarm_mode;//报警工作模式
    uint16_t sleep_seconds;//休眠持续时间
    uint16_t heartbeat_seconds;//心跳周期
    uint16_t channel_enable_mask;//六路测量通道使能位
    uint16_t alarm_enable_mask;//六路报警检测使能位
    uint16_t alarm_scan_ms;//报警扫描周期
    uint16_t report_data_mask;//自动上报通道选择位
    uint16_t version01;//主版本号和次版本号
    uint16_t version23;//修订版本号和编译版本号
    uint16_t alarm_total;//当前报警记录总数
    uint16_t alarm_index;//最新一条报警记录编号
    uint16_t device_state;//设备运行状态代码
    uint16_t last_error;//最近一次错误代码
    uint16_t update_state;//固件升级状态
    uint16_t reset_reason;//最近一次复位原因
    uint8_t auto_report;//自动上报状态
    uint8_t heartbeat;//心跳状态
    uint8_t alarm_enable;//报警检测状态
    uint8_t device_running;//设备正常运行状态
    uint8_t sampling_ready;//采样数据准备状态
    uint8_t update_pending;//升级请求等待状态
    uint8_t sleeping;//设备休眠状态
    uint8_t flash_ready;//Flash工作状态
    uint8_t config_saved;//参数保存状态
    uint8_t hardware_fault;//硬件故障状态
    uint8_t communication_active;//有效通信状态
    uint8_t sampling_enable;//数据采集使能状态
    uint8_t dac_enable;//DAC输出使能状态
    MD_AlarmRecord_t alarm_record[APP_MD_IR_ALARM_RECORD_COUNT];//最多20条报警记录
} MD_Data_t;//全部Modbus业务数据

extern MD_Data_t md_data;//当前全部Modbus业务数据
void APP_Modbus_Init(void);//初始化Modbus从机地址、业务默认值和四类数据区
void md_ji_cun_qi_maker(void);//刷新四类Modbus数据区，供调度器周期调用
//modbus功能处理
#define APP_MD_EXTER_OK 0U //MD_Exter已经处理成功
#define APP_MD_EXTER_NOT_HANDLED 0xFFU //MD_Exter没有处理当前赛时新增功能码
uint8_t MD_Task(void);//识别并处理一次Modbus请求，是Modbus返回1，不是Modbus返回0
uint8_t MD_Exter(void);//处理正式题新增功能码，成功返回0，异常返回异常码，未处理返回0xFF
void MD_Write_Exter(void);//处理标准写功能码写入正式题新增寄存器或线圈后的业务动作
void MD_Exception(uint8_t function, uint8_t exception);//组装并发送标准Modbus异常响应


#endif

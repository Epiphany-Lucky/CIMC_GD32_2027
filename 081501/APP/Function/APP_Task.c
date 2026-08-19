/**
 * @file    APP_Task.c
 * @brief   自定义报文应用层业务处理与周期任务。
 *
 * @details
 * 本文件负责六路测量数据刷新、业务参数持久化、报警记录维护、
 * 已解析报文命令处理，以及心跳、自动上报、休眠、升级和复位等周期动作。
 * 协议帧的接收与基础校验由协议层完成；本文件只处理已经解析完成的请求。
 *
 * @note    需要中断通信的动作统一延迟到当前应答发送完成后执行。
 */
#include "APP_Task.h"
#include "LED.h"
#include <stdint.h>

/* ============================ Flash 持久化布局 ============================ */
/*
 * 配置区和报警区使用不同地址，避免参数保存与报警记录擦写相互影响。
 * 每个区都带有独立格式标志，启动时可据此识别首次上电、数据损坏或
 * 旧版本布局，防止把无效数据直接恢复到运行参数中。
 */
#define BW_CONFIG_FLASH_ADDRESS 0x2000U   // 自定义报文变比、阈值和DAC掉电参数区
#define BW_CONFIG_FLASH_FLAG 0x42574631UL // BWF1，决赛通讯格式配置标志
#define BW_ALARM_HEAD_ADDRESS 0x3000U     // 报警记录头信息Flash地址
#define BW_ALARM_DATA_ADDRESS 0x4000U     // 报警记录循环数据区Flash地址
#define BW_ALARM_FLASH_FLAG 0x4257414CUL  // BWAL，判断报警头信息是否有效

/**
 * @brief 需要掉电保存的自定义报文业务参数。
 *
 * @details
 * 数组下标必须与 BW_CHANNEL_* 通道编号保持一致，以保证自定义报文、
 * Modbus 和 Flash 中的六路数据使用同一顺序。
 */
typedef struct
{
    uint32_t flag;                 /**< 固定为 BW_CONFIG_FLASH_FLAG 的格式标志。 */
    float ratio[BW_CHANNEL_COUNT]; /**< 六路变比，顺序与 Modbus 六通道一致。 */
    float limit[BW_CHANNEL_COUNT]; /**< 六路报警阈值，顺序与 Modbus 六通道一致。 */
    uint16_t dac_value;            /**< 12 位 DAC 输出值，合法范围为 0～4095。 */
    uint8_t report_code;           /**< 自动上报周期代码，当前支持 1/2/3。 */
    uint8_t data_bits;             /**< 0=7位，1=8位。 */
    uint8_t stop_bits;             /**< 1或2位停止位。 */
    uint8_t parity;                /**< 0无、1奇、2偶。 */
} BW_Config_t;

/**
 * @brief 报警记录循环区的头信息。
 *
 * @details
 * 头信息用于在掉电重启后恢复循环写入位置、有效记录数量及报警模式。
 * index 为最新记录所在槽位，取值 0 表示当前没有记录，1～20 表示有效槽位。
 */
typedef struct
{
    uint32_t flag;    /**< 固定为 BW_ALARM_FLASH_FLAG 的格式标志。 */
    uint8_t index;    /**< 最新一条报警记录编号，范围 0～BW_ALARM_RECORD_MAX。 */
    uint8_t total;    /**< 当前有效报警记录总数，范围 0～BW_ALARM_RECORD_MAX。 */
    uint8_t mode;     /**< 报警工作模式，当前支持 1（即时打印）和 2（仅保存）。 */
    uint8_t reserved; /**< 保持结构体按 4 字节排列，当前必须写 0。 */
} BW_AlarmHead_t;

/**
 * @brief 一条报警记录的持久化格式。
 *
 * @details
 * time 保存 Unix 时间戳；channel 保存触发报警的通道号；limit 和 value
 * 分别保存触发瞬间的阈值与测量值，便于后续查询时还原现场信息。
 */
typedef struct
{
    uint32_t time;       /**< 报警发生时的 Unix 时间戳。 */
    uint8_t channel;     /**< 发生报警的通道号。 */
    uint8_t reserved[3]; /**< 保持后续 float 按 4 字节对齐。 */
    float limit;         /**< 报警发生时生效的阈值。 */
    float value;         /**< 报警发生时的实际测量值。 */
} BW_AlarmRecord_t;

/* ============================ 运行时状态 ============================ */
/*
 * 下列变量构成 APP 任务的运行时状态：
 * - *_pending 表示命令已应答，但危险动作尚未执行；
 * - *_last_*_ms 用于基于系统毫秒计数器实现非阻塞周期调度；
 * - bw_channel_data 是报文和 Modbus 共用的六路业务数据源。
 */
uint32_t bw_boot_ms = 0U;              // 本次上电完成初始化时的系统毫秒值
uint8_t bw_ready = 0U;                 // 自定义报文应用层完成初始化标志
uint8_t bw_heartbeat_sent = 0U;        // 本次上电一次性心跳已经发送标志
uint8_t bw_reboot_pending = 0U;        // 等待成功应答发送完成后软件复位
uint8_t bw_baud_code = 0x13U;          // 当前波特率代码，默认19200
uint8_t bw_data_bits = 1U;             // 1表示8数据位
uint8_t bw_stop_bits = 1U;             // 1位停止位
uint8_t bw_parity = 0U;                // 无校验
BW_ChannelData_t bw_channel_data;      // 报文与Modbus共用的六通道实时值、变比、阈值和报警状态
uint16_t bw_dac_value = 0U;            // 当前12位DAC输出设定值
uint8_t bw_auto_report = 0U;           // 自动上报使能状态
uint8_t bw_report_code = 0x01U;        // 自动上报周期代码，默认每1秒
uint32_t bw_last_report_ms = 0U;       // 上一次自动上报时间
uint8_t bw_alarm_index = 0U;           // 当前最新一条报警记录编号
uint8_t bw_alarm_total = 0U;           // 当前有效报警记录总数
uint8_t bw_alarm_mode = 2U;            // 报警工作模式，默认模式2
uint32_t bw_last_alarm_ms = 0U;        // 上一次报警扫描时间
uint8_t bw_sleep_pending = 0U;         // 等待进入休眠标志
uint8_t bw_baud_pending = 0U;          // 等待切换USART1波特率标志
uint32_t bw_pending_baudrate = 19200U; // 应答发送完成后使用的新波特率
uint8_t bw_update_pending = 0U;        // 等待写入升级请求并进入Bootloader标志

static uint8_t bw_factory_pending = 0U;  // 成功应答发送后执行恢复出厂并重启
static uint8_t bw_rollback_pending = 0U; // 成功应答发送后写回滚请求并重启

uint8_t current_flag = 0U;
/* ============================ 命令到通道的映射 ============================ */
/*
 * 四张表按通道号保存同一组命令的对应关系。命令处理函数通过统一查表
 * 逻辑复用六路读写流程，避免为每一路复制一套几乎相同的分支代码。
 */
static const uint16_t bw_get_channel_command[BW_CHANNEL_COUNT] =
    {
        BW_COMMAND_GET_SAMPLE_VOLTAGE1,
        BW_COMMAND_GET_SAMPLE_VOLTAGE2,
        BW_COMMAND_GET_CURRENT,
}; // 六路实时值查询命令表
static const uint16_t bw_set_ratio_command[BW_CHANNEL_COUNT] =
    {
        BW_COMMAND_SET_RATIO_SAMPLE_VOLTAGE1,
        BW_COMMAND_SET_RATIO_SAMPLE_VOLTAGE2,
        BW_COMMAND_SET_RATIO_CURRENT,
}; // 六路变比设置命令表
static const uint16_t bw_get_limit_command[BW_CHANNEL_COUNT] =
    {
        BW_COMMAND_GET_LIMIT_SAMPLE_VOLTAGE1,
        BW_COMMAND_GET_LIMIT_SAMPLE_VOLTAGE2,
        BW_COMMAND_GET_LIMIT_CURRENT,
}; // 六路阈值查询命令表
static const uint16_t bw_set_limit_command[BW_CHANNEL_COUNT] =
    {
        BW_COMMAND_SET_LIMIT_SAMPLE_VOLTAGE1,
        BW_COMMAND_SET_LIMIT_SAMPLE_VOLTAGE2,
        BW_COMMAND_SET_LIMIT_CURRENT,
}; // 六路阈值设置命令表

/**
 * @brief 刷新六路实时测量值。
 *
 * @details
 * 从各硬件数据源读取当前值，并按统一通道顺序乘以对应变比，结果写入
 * bw_channel_data.channel。该函数不修改 ratio、limit 和 alarm，报文查询、
 * Modbus 查询及报警扫描都应在需要最新数据时调用本函数。
 */
void BW_Channel_Refresh(void)
{
    bw_channel_data.channel[BW_CHANNEL_CURRENT] =
        (BW_SOURCE_CURRENT - 4.0f) * bw_channel_data.ratio[BW_CHANNEL_CURRENT];
    bw_channel_data.channel[BW_CHANNEL_SAMPLE_VOLTAGE1] =
        BW_SOURCE_SAMPLE_VOLTAGE1 * bw_channel_data.ratio[BW_CHANNEL_SAMPLE_VOLTAGE1];
    bw_channel_data.channel[BW_CHANNEL_SAMPLE_VOLTAGE2] =
        BW_SOURCE_SAMPLE_VOLTAGE2 * bw_channel_data.ratio[BW_CHANNEL_SAMPLE_VOLTAGE2];
}

/**
 * @brief 将自动上报周期代码转换为毫秒数。
 *
 * @return 代码 2 返回 3000 ms，代码 3 返回 5000 ms，其余值按 1000 ms 处理。
 */
static uint32_t bw_report_period_ms(void)
{
    if (bw_report_code == 0x02U)
        return 3000U;
    if (bw_report_code == 0x03U)
        return 5000U;
    return 1000U;
}

/**
 * @brief 判断指定年份是否为闰年。
 * @param year 公历年份。
 * @return 闰年返回 1，平年返回 0。
 */
static uint8_t bw_is_leap_year(uint16_t year)
{
    if ((year % 4U) == 0U && (year % 100U) != 0U)
        return 1U;
    return (year % 400U) == 0U ? 1U : 0U;
}

/**
 * @brief 获取指定年份和月份的天数。
 * @param year  公历年份，用于判断 2 月天数。
 * @param month 公历月份，取值范围为 1～12。
 * @return 指定月份的总天数。
 */
static uint8_t bw_month_days(uint16_t year, uint8_t month)
{
    static const uint8_t days[12] = {31U, 28U, 31U, 30U, 31U, 30U, 31U, 31U, 30U, 31U, 30U, 31U};

    if (month == 2U && bw_is_leap_year(year) != 0U)
        return 29U;
    return days[month - 1U];
}

/**
 * @brief 读取 RTC 并转换为 Unix 时间戳。
 *
 * @details
 * Unix 时间戳以 1970-01-01 00:00:00 为起点。RTC 驱动返回的年份是相对
 * 2000 年的偏移值，因此这里先恢复完整年份，再累计此前完整年份和月份的天数。
 *
 * @return 当前 RTC 时间对应的秒数。
 */
uint32_t bw_get_time(void)
{
    rtc_parameter_struct time;
    uint32_t days = 0U;
    uint16_t year;
    uint16_t current_year;
    uint8_t month;

    rtc_get_time(&time);
    year = (uint16_t)(2000U + time.year);

    for (current_year = 1970U; current_year < year; current_year++)
        days += bw_is_leap_year(current_year) != 0U ? 366U : 365U;
    for (month = 1U; month < time.month; month++)
        days += bw_month_days(year, month);
    days += (uint32_t)(time.date - 1U);

    return days * 86400U + (uint32_t)time.hour * 3600U + (uint32_t)time.minute * 60U + time.second;
}

/**
 * @brief 将 Unix 时间戳转换为年月日时分秒并写入 RTC。
 * @param seconds 从 1970-01-01 00:00:00 开始计数的秒数。
 *
 * @details
 * 函数先拆分出完整天数和当天剩余秒数，再逐年、逐月扣除天数，最终得到
 * RTC 所需的年月日时分秒字段。
 */
void bw_set_time(uint32_t seconds)
{
    uint32_t days = seconds / 86400U;
    uint32_t remain = seconds % 86400U;
    uint16_t year = 1970U;
    uint16_t year_days;
    uint8_t month = 1U;
    uint8_t month_days;

    while (1)
    {
        year_days = bw_is_leap_year(year) != 0U ? 366U : 365U;
        if (days < year_days)
            break;
        days -= year_days;
        year++;
    }

    while (1)
    {
        month_days = bw_month_days(year, month);
        if (days < month_days)
            break;
        days -= month_days;
        month++;
    }

    rtc_set_time(year, month, (uint8_t)(days + 1U), (uint8_t)(remain / 3600U), (uint8_t)((remain % 3600U) / 60U), (uint8_t)(remain % 60U));
}

/**
 * @brief 读取 Boot 参数区中保存的实际串口波特率。
 * @return 已保存且非零的波特率；参数读取失败或值为 0 时返回默认波特率。
 */
uint32_t bw_get_baudrate(void)
{
    BootParam_t parameter;

    if (Boot_ParamLoad(&parameter) && parameter.baudrate != 0U)
        return parameter.baudrate;
    return BOOT_DEFAULT_BAUDRATE;
}

/**
 * @brief 保存自定义报文业务配置。
 *
 * @details
 * 将当前六路变比、六路报警阈值、DAC 输出值和自动上报周期打包后写入
 * 外部 SPI Flash；若 TF 卡已经初始化，同时同步更新 config.ini。
 */
void BW_Config_Save(void)
{
    BW_Config_t config;
    uint8_t channel;

    config.flag = BW_CONFIG_FLASH_FLAG;
    for (channel = 0U; channel < BW_CHANNEL_COUNT; channel++)
    {
        config.ratio[channel] = bw_channel_data.ratio[channel]; // 保存对应通道变比
        config.limit[channel] = bw_channel_data.limit[channel]; // 保存对应通道报警阈值
    }
    config.dac_value = bw_dac_value;
    config.report_code = bw_report_code;
    config.data_bits = bw_data_bits;
    config.stop_bits = bw_stop_bits;
    config.parity = bw_parity;
    spi_flash_buffer_erase(BW_CONFIG_FLASH_ADDRESS, sizeof(config));
    spi_flash_buffer_write((uint8_t *)&config, BW_CONFIG_FLASH_ADDRESS, sizeof(config));
    /*
     * TF卡已初始化时，同步更新config.ini；
     * 未初始化时函数会直接返回，不影响SPI Flash保存。
     */
    (void)APP_TF_SaveConfig();
}

/**
 * @brief 从外部 Flash 恢复业务配置。
 *
 * @details
 * 只有格式标志、DAC 范围和上报周期同时有效时才使用 Flash 内容。否则
 * 写入初始默认值并立即持久化，确保后续启动拥有可识别的配置块。
 */
static void bw_config_load(void)
{
    BW_Config_t config;
    uint8_t channel;

    spi_flash_buffer_read((uint8_t *)&config, BW_CONFIG_FLASH_ADDRESS, sizeof(config));
    if (config.flag == BW_CONFIG_FLASH_FLAG && config.dac_value <= 4095U && config.report_code >= 1U && config.report_code <= 3U && config.data_bits <= 1U && config.stop_bits >= 1U && config.stop_bits <= 2U && config.parity <= 2U)
    {
        for (channel = 0U; channel < BW_CHANNEL_COUNT; channel++)
        {
            bw_channel_data.ratio[channel] = config.ratio[channel]; // 恢复对应通道变比
            bw_channel_data.limit[channel] = config.limit[channel]; // 恢复对应通道报警阈值
        }
        bw_dac_value = config.dac_value;
        bw_report_code = config.report_code;
        bw_data_bits = config.data_bits;
        bw_stop_bits = config.stop_bits;
        bw_parity = config.parity;
    }
    else
    {
        for (channel = 0U; channel < BW_CHANNEL_COUNT; channel++)
        {
            bw_channel_data.ratio[channel] = 1.0f; // 六路默认变比均为1.0
            bw_channel_data.limit[channel] = 3.3f; // 六路默认报警阈值均为3.3
            bw_channel_data.alarm[channel] = 0U;   // 六路报警状态默认清零
        }
        bw_dac_value = 0U;
        bw_report_code = 0x01U;
        bw_data_bits = 1U;
        bw_stop_bits = 1U;
        bw_parity = 0U;
        BW_Config_Save();
    }
}

/**
 * @brief 根据最新测量值和阈值立即刷新六路报警状态。
 *
 * @details
 * 报警判定采用“测量值大于阈值”规则；满足条件时状态为 1，否则为 0。
 * 该函数只刷新当前状态，不写入报警历史记录。
 */
void BW_Alarm_Refresh(void)
{
    BW_Channel_Refresh();
    if (bw_channel_data.channel[2] <= 0)
        bw_channel_data.alarm[2] = 1;
    
}

/**
 * @brief 保存报警记录循环区的头信息。
 *
 * @details
 * 头信息记录最新槽位、有效记录数和报警工作模式。每次更新前擦除头部
 * 所在 Flash 区，再写入带格式标志的新头信息。
 */
void BW_Alarm_SaveHead(void)
{
    BW_AlarmHead_t head;

    head.flag = BW_ALARM_FLASH_FLAG;
    head.index = bw_alarm_index;
    head.total = bw_alarm_total;
    head.mode = bw_alarm_mode;
    head.reserved = 0U;
    spi_flash_buffer_erase(BW_ALARM_HEAD_ADDRESS, sizeof(head));
    spi_flash_buffer_write((uint8_t *)&head, BW_ALARM_HEAD_ADDRESS, sizeof(head));
}

/**
 * @brief 从外部 Flash 恢复报警记录管理信息。
 *
 * @details
 * 若头信息校验失败，则将循环索引、记录数和报警模式恢复为默认值，并
 * 写入一份有效头信息；报警数据区的历史内容不会在此处逐条扫描。
 */
static void bw_alarm_load(void)
{
    BW_AlarmHead_t head;

    spi_flash_buffer_read((uint8_t *)&head, BW_ALARM_HEAD_ADDRESS, sizeof(head));
    if (head.flag == BW_ALARM_FLASH_FLAG && head.index <= BW_ALARM_RECORD_MAX && head.total <= BW_ALARM_RECORD_MAX && head.mode >= 1U && head.mode <= 2U)
    {
        bw_alarm_index = head.index;
        bw_alarm_total = head.total;
        bw_alarm_mode = head.mode;
    }
    else
    {
        bw_alarm_index = 0U;
        bw_alarm_total = 0U;
        bw_alarm_mode = 2U;
        BW_Alarm_SaveHead();
    }
}

/**
 * @brief 将一条新报警记录写入 Flash 循环区。
 * @param channel 触发报警的通道号。
 * @param limit   触发瞬间生效的报警阈值。
 * @param value   触发瞬间的实际测量值。
 *
 * @details
 * 记录槽位按 1～BW_ALARM_RECORD_MAX 循环递增；记录数未满时递增，满后
 * 保持最大值并覆盖最旧槽位。记录正文写入后再保存头信息，保证重启时可恢复。
 */
static void bw_alarm_save_record(uint8_t channel, float limit, float value)
{
    BW_AlarmRecord_t record;
    uint32_t address;

    bw_alarm_index++;
    if (bw_alarm_index > BW_ALARM_RECORD_MAX)
        bw_alarm_index = 1U;
    if (bw_alarm_total < BW_ALARM_RECORD_MAX)
        bw_alarm_total++;

    record.time = bw_get_time();
    record.channel = channel;
    record.reserved[0] = 0U;
    record.reserved[1] = 0U;
    record.reserved[2] = 0U;
    record.limit = limit;
    record.value = value;
    address = BW_ALARM_DATA_ADDRESS + (uint32_t)(bw_alarm_index - 1U) * sizeof(record);
    spi_flash_buffer_erase(address, sizeof(record));
    spi_flash_buffer_write((uint8_t *)&record, address, sizeof(record));
    BW_Alarm_SaveHead();
}

/**
 * @brief 将一条报警记录格式化为串口可读文本并输出。
 * @param record 待读取的报警记录，不能为 NULL。
 */
static void bw_alarm_print_record(const BW_AlarmRecord_t *record)
{
    uint32_t days = record->time / 86400U;
    uint32_t remain = record->time % 86400U;
    uint16_t year = 1970U;
    uint16_t year_days;
    uint8_t month = 1U;
    uint8_t month_total;

    while (1)
    {
        year_days = bw_is_leap_year(year) != 0U ? 366U : 365U;
        if (days < year_days)
            break;
        days -= year_days;
        year++;
    }

    while (1)
    {
        month_total = bw_month_days(year, month);
        if (days < month_total)
            break;
        days -= month_total;
        month++;
    }

    RS485_Printf("%04u-%02u-%02u %02lu:%02lu:%02lu | CH%u | %.2f | %.2f\r\n", year, month, (uint8_t)(days + 1U), remain / 3600U, (remain % 3600U) / 60U, remain % 60U, record->channel, record->limit, record->value);
}

/**
 * @brief 按从新到旧的顺序输出最近 10 条报警记录。
 *
 * @details
 * 实际输出数量取有效记录数与 10 的较小值；当记录槽位回绕到 1 时，
 * 下一条记录从 BW_ALARM_RECORD_MAX 槽位继续读取。
 */
static void bw_alarm_read_records(void)
{
    BW_AlarmRecord_t record;
    uint8_t remaining;
    uint8_t index;
    uint32_t address;

    if (bw_alarm_total == 0U)
    {
        RS485_Printf("empty\r\n");
        return;
    }

    remaining = bw_alarm_total >= 10U ? 10U : bw_alarm_total;
    index = bw_alarm_index;
    while (remaining > 0U)
    {
        address = BW_ALARM_DATA_ADDRESS + (uint32_t)(index - 1U) * sizeof(record);
        spi_flash_buffer_read((uint8_t *)&record, address, sizeof(record));
        bw_alarm_print_record(&record);
        remaining--;
        index = index > 1U ? (uint8_t)(index - 1U) : BW_ALARM_RECORD_MAX;
    }
}

/**
 * @brief 扫描六路报警条件并记录新的越界事件。
 *
 * @details
 * 通过保存扫描前的 alarm 状态，只在状态由正常变为越限的“上升沿”写入
 * 一次历史记录，避免某一路持续越限时每 100 ms 重复写 Flash。报警模式为
 * 1 时还会立即把刚写入的记录打印到 RS485；模式为 2 时仅保存记录。
 */
static void bw_alarm_scan(void)
{
    BW_AlarmRecord_t record;
    uint32_t address;
    uint8_t channel;
    uint8_t old_alarm[BW_CHANNEL_COUNT];

    memcpy(old_alarm, bw_channel_data.alarm, sizeof(old_alarm)); // 保存刷新前状态，用于只在越界沿写一次记录
    BW_Channel_Refresh();
    for (channel = 0U; channel < BW_CHANNEL_COUNT; channel++)
    {
        if (bw_channel_data.channel[channel] > bw_channel_data.limit[channel])
        {
            bw_channel_data.alarm[channel] = 1U;
            if (old_alarm[channel] == 0U)
            {
                bw_alarm_save_record(channel, bw_channel_data.limit[channel], bw_channel_data.channel[channel]);
                if (bw_alarm_mode == 1U)
                {
                    address = BW_ALARM_DATA_ADDRESS + (uint32_t)(bw_alarm_index - 1U) * sizeof(record);
                    spi_flash_buffer_read((uint8_t *)&record, address, sizeof(record));
                    bw_alarm_print_record(&record);
                }
            }
        }
        else
            bw_channel_data.alarm[channel] = 0U;
    }
}

/**
 * @brief 组装并发送一条自定义报文回复。
 * @param type        报文类型。
 * @param command     报文命令字。
 * @param content     内容区首地址；无内容时传入 NULL 或 0。
 * @param content_len 内容区长度。
 *
 * @details
 * bw_Reply 负责填充发送缓冲区；仅当组帧成功时才调用 bw_reply_back，
 * 以避免把无效帧交给底层发送器。
 */
static void bw_send_reply(uint8_t type,
                          uint16_t command,
                          const uint8_t *content,
                          uint8_t content_len)
{
    if (bw_Reply(bw_device_id,
                 type,
                 command,
                 content,
                 content_len))
        bw_reply_back();
}

/**
 * @brief 发送固定格式的成功应答。
 * @param command 与请求对应的命令字。
 */
static void bw_send_ok(uint16_t command)
{
    if (bw_Ok(bw_device_id, command))
        bw_reply_back();
}

/**
 * @brief 发送统一格式的错误应答。
 *
 * @details
 * 错误应答不携带具体错误码，协议约定统一使用 0xEEEE 内容表示请求
 * 类型、长度或参数校验失败。
 */
static void bw_send_error(void)
{
    if (bw_Error(bw_device_id))
        bw_reply_back();
}

/**
 * @brief 发送不带内容的设备心跳报文。
 */
static void bw_send_heartbeat(void)
{
    bw_send_reply(BW_TYPE_HEARTBEAT,
                  BW_COMMAND_HEARTBEAT,
                  0,
                  0U);
}

/**
 * @brief 组装并发送一次自动上报数据。
 *
 * @details
 * 内容区依次为 1 个 32 位 Unix 时间戳和 6 个按固定顺序排列的 float，
 * 总长度为 4 + 6 × 4 = 28 字节。发送前重新刷新六路测量值。
 */
static void bw_send_auto_data(void)
{
    uint32_t time = bw_get_time();

    BW_Channel_Refresh();
    bw_content_start();
    bw_Content(BW_CONTENT_U32,
               &time,
               1U);
    bw_Content(BW_CONTENT_FLOAT,
               bw_channel_data.channel,
               BW_CHANNEL_COUNT);
    bw_send_reply(BW_TYPE_ACK,
                  BW_COMMAND_AUTO_START,
                  bw_content,
                  (uint8_t)bw_content_len);
}

/**
 * @brief 从协议内容区读取一个大端 16 位无符号整数。
 * @param data 指向至少 2 字节内容区的指针。
 * @return 按高字节在前解释后的 16 位整数。
 */
static uint16_t bw_get_u16(const uint8_t *data)
{
    return (uint16_t)(((uint16_t)data[0] << 8U) | data[1]);
}

/**
 * @brief 从协议内容区读取一个大端 32 位无符号整数。
 * @param data 指向至少 4 字节内容区的指针。
 * @return 按高字节在前解释后的 32 位整数。
 */
static uint32_t bw_get_u32(const uint8_t *data)
{
    return ((uint32_t)data[0] << 24U) | ((uint32_t)data[1] << 16U) | ((uint32_t)data[2] << 8U) | data[3];
}

/**
 * @brief 从协议内容区读取一个大端 IEEE 754 单精度浮点数。
 * @param data 指向至少 4 字节内容区的指针。
 * @return 解码后的 float 值。
 *
 * @details
 * 先按协议字节序拼出 32 位位模式，再通过 memcpy 转换为 float，避免
 * 对未对齐地址进行直接强制类型转换所带来的访问风险。
 */
static float bw_get_float(const uint8_t *data)
{
    uint32_t bits = bw_get_u32(data);
    float value;

    memcpy(&value, &bits, sizeof(value));
    return value;
}

/**
 * @brief 在一张六路命令表中查找命令对应的通道号。
 * @param command       待查找的命令字。
 * @param command_table 长度为 BW_CHANNEL_COUNT 的命令表。
 * @return 找到时返回 0～BW_CHANNEL_COUNT-1；未找到时返回 BW_CHANNEL_COUNT。
 */
static uint8_t bw_find_channel(uint16_t command,
                               const uint16_t *command_table)
{
    uint8_t channel;

    for (channel = 0U; channel < BW_CHANNEL_COUNT; channel++)
    {
        if (command_table[channel] == command)
            return channel;
    }
    return BW_CHANNEL_COUNT; // 返回6表示当前命令不在该六路命令表中
}

/**
 * @brief 校验并掉电保存新的设备 ID。
 * @param device_id 待设置的设备 ID。
 * @return 保存成功返回 1；参数非法或 Boot 参数保存失败返回 0。
 *
 * @details
 * 设备 ID 0 和广播 ID 不能作为本机单播地址。保存成功后同时更新运行时
 * 的 bw_device_id，使后续回复立即使用新地址。
 */
static uint8_t bw_save_device_id(uint16_t device_id)
{
    BootParam_t parameter;

    if (device_id == 0U || device_id == BW_DEVICE_ID_BROADCAST)
        return 0U;
    if (!Boot_ParamLoad(&parameter))
        Boot_ParamSetDefault(&parameter);
    parameter.device_id = device_id;
    if (!Boot_ParamSave(&parameter))
        return 0U;
    bw_device_id = device_id;
    return 1U;
}

/**
 * @brief 校验并保存波特率代码，安排应答完成后的串口切换。
 * @param code 波特率代码：0x11=4800、0x12=9600、0x13=19200、0x14=115200。
 * @return 代码合法且 Boot 参数保存成功返回 1，否则返回 0。
 *
 * @details
 * 本函数只保存参数并设置切换挂起标志，不在当前报文处理过程中直接重配
 * USART1，确保设置命令的成功应答仍能按旧波特率完整发送出去。
 */
static uint8_t bw_save_baud_code(uint8_t code)
{
    BootParam_t parameter;
    uint32_t baudrate = 0U;

    if (code == 0x11U)
        baudrate = 4800U;
    else if (code == 0x12U)
        baudrate = 9600U;
    else if (code == 0x13U)
        baudrate = 19200U;
    else if (code == 0x14U)
        baudrate = 115200U;
    if (baudrate == 0U)
        return 0U;

    if (!Boot_ParamLoad(&parameter))
        Boot_ParamSetDefault(&parameter);
    parameter.device_id = bw_device_id;
    parameter.baudrate = baudrate;
    if (!Boot_ParamSave(&parameter))
        return 0U;

    bw_baud_code = code;
    bw_pending_baudrate = baudrate;
    bw_baud_pending = 1U;
    return 1U;
}

/**
 * @brief 恢复自定义报文业务参数和 Boot 参数默认值。
 * @return 全部 Boot 参数保存成功返回 1，否则返回 0。
 *
 * @details
 * 函数会恢复六路变比、阈值、报警模式、DAC、上报周期、设备 ID、波特率
 * 和升级状态，同时擦除报警记录数据区。调用方负责根据返回值决定是否复位。
 */
static uint8_t bw_factory_reset(void)
{
    BootParam_t parameter;
    uint8_t channel;

    for (channel = 0U; channel < BW_CHANNEL_COUNT; channel++)
    {
        bw_channel_data.ratio[channel] = 1.0f; // 恢复对应通道默认变比
        bw_channel_data.limit[channel] = 3.3f; // 恢复对应通道默认报警阈值
        bw_channel_data.alarm[channel] = 0U;   // 清除对应通道当前报警状态
    }
    bw_dac_value = 0U;
    bw_report_code = 0x01U;
    bw_auto_report = 0U;
    bw_alarm_index = 0U;
    bw_alarm_total = 0U;
    bw_alarm_mode = 2U;
    DAC_PA4_SetValue(0U);
    BW_Config_Save();
    spi_flash_sector_erase(BW_ALARM_DATA_ADDRESS);
    BW_Alarm_SaveHead();

    if (!Boot_ParamLoad(&parameter))
        Boot_ParamSetDefault(&parameter);
    parameter.device_id = BOOT_DEFAULT_DEVICE_ID;
    parameter.baudrate = BOOT_DEFAULT_BAUDRATE;
    parameter.update_state = BOOT_UPDATE_IDLE;
    parameter.last_error = BOOT_ERROR_NONE;
    return Boot_ParamSave(&parameter) ? 1U : 0U;
}

/**
 * @brief 处理当前请求中的已知命令。
 * @return 已识别并完成处理（包括已发送错误应答）返回 1；未识别返回 0。
 *
 * @details
 * 函数先处理心跳，再统一校验请求类型，然后通过四张通道命令表处理六路
 * 查询/设置命令，最后进入 switch 处理系统、时间、报警、升级等命令。
 * 对于会改变通信状态或触发复位的命令，只设置挂起标志，由周期任务延后执行。
 */
static uint8_t bw_process_known_command(void)
{
    BootParam_t parameter;
    uint32_t value32;
    uint16_t value16;
    float value_float;
    uint8_t device_info[8];
    uint8_t channel;

    /*
     * 广播寻找请求属于心跳类报文，必须在普通命令类型校验之前处理；
     * 只有命令字正确且无内容时才回复心跳，避免误响应其他广播帧。
     */
    if (bw_request.type == BW_TYPE_HEARTBEAT &&
        bw_request.command == BW_COMMAND_FIND &&
        bw_request.content_len == 0U)
    {
        bw_send_heartbeat();
        return 1U;
    }

    /* 后续已知命令都要求请求类型为普通命令帧。 */
    if (bw_request.type != BW_TYPE_COMMAND)
    {
        bw_send_error();
        return 1U;
    }

    /* ------------------------ 六路实时值查询 ------------------------ */
    channel = bw_find_channel(bw_request.command,
                              bw_get_channel_command);
    if (channel < BW_CHANNEL_COUNT - 1)
    {
        if (bw_request.content_len != 0U)
            bw_send_error();
        else
        {
            BW_Channel_Refresh();
            bw_content_start();
            bw_Content(BW_CONTENT_FLOAT, &bw_channel_data.channel[channel], 1U);
            bw_send_reply(BW_TYPE_ACK, bw_request.command, bw_content, (uint8_t)bw_content_len);
        }
        return 1U;
    }
    else
    {
        if (channel == BW_CHANNEL_CURRENT)
        {
            if (bw_request.content_len != 0U)
                bw_send_error();
            else
            {
                BW_Channel_Refresh();
                if (bw_channel_data.channel[BW_CHANNEL_CURRENT] < 0.0f)
                {
                    current_flag = 1;
                    ucLed[3] = current_flag;
                    bw_content[0] = 0x01U;
                    bw_content[1] = 0xFFU;
                    bw_content[2] = 0xFFU;
                    bw_content[3] = 0xFFU;
                    bw_content[4] = 0xFFU;
                    bw_Content(BW_CONTENT_FLOAT, &bw_channel_data.channel[channel], 1U);
                    bw_send_reply(BW_TYPE_ACK, bw_request.command, bw_content, (uint8_t)bw_content_len);
                }
                else
                {
                    bw_content_Current_start();
                    current_flag = 0;
                    ucLed[3] = current_flag;
                    bw_content[0] = 0x00U;
                    bw_Content(BW_CONTENT_FLOAT, &bw_channel_data.channel[channel], 1U);
                    bw_send_reply(BW_TYPE_ACK, bw_request.command, bw_content, (uint8_t)bw_content_len);
                }
            }
            return 1U;
        }
    }

    /* ------------------------ 六路变比设置 ------------------------ */
    channel = bw_find_channel(bw_request.command, bw_set_ratio_command);
    if (channel < BW_CHANNEL_COUNT)
    {
        if (bw_request.content_len != 4U)
            bw_send_error();
        else
        {
            value_float = bw_get_float(bw_request.content);
            /* 变比必须为有限的正数，且限制在协议约定的工程范围内。 */
            if (!(value_float > 0.0f) || value_float > 1000.0f)
                bw_send_error();
            else
            {
                bw_channel_data.ratio[channel] = value_float;
                BW_Channel_Refresh();
                BW_Config_Save();
                bw_send_ok(bw_request.command);
            }
        }
        return 1U;
    }

    /* ------------------------ 六路报警阈值查询 ------------------------ */
    channel = bw_find_channel(bw_request.command, bw_get_limit_command);
    if (channel < BW_CHANNEL_COUNT)
    {
        if (bw_request.content_len != 0U)
            bw_send_error();
        else
        {
            bw_content_start();
            bw_Content(BW_CONTENT_FLOAT, &bw_channel_data.limit[channel], 1U);
            bw_send_reply(BW_TYPE_ACK, bw_request.command, bw_content, (uint8_t)bw_content_len);
        }
        return 1U;
    }

    /* ------------------------ 六路报警阈值设置 ------------------------ */
    channel = bw_find_channel(bw_request.command, bw_set_limit_command);
    if (channel < BW_CHANNEL_COUNT)
    {
        if (bw_request.content_len != 4U)
            bw_send_error();
        else
        {
            value_float = bw_get_float(bw_request.content);
            /* NaN 通过大小比较时不会命中范围判断，因此先显式排除 NaN。 */
            if (value_float != value_float || value_float < -100000.0f || value_float > 100000.0f)
                bw_send_error();
            else
            {
                bw_channel_data.limit[channel] = value_float;
                bw_channel_data.alarm[channel] = 0U;
                BW_Config_Save();
                bw_send_ok(bw_request.command);
            }
        }
        return 1U;
    }

    /* ------------------------ 系统与基础参数命令 ------------------------ */
    switch (bw_request.command)
    {
    case BW_COMMAND_REBOOT:
        /* 先发送成功应答，再由 bw_deferred_actions 执行复位。 */
        if (bw_request.content_len != 0U)
            bw_send_error();
        else
        {
            bw_send_ok(bw_request.command);
            bw_reboot_pending = 1U;
        }
        return 1U;

    case BW_COMMAND_FACTORY_RESET:
        /* 恢复出厂包含 Flash 擦除和重启，必须延迟到应答发送完成之后。 */
        if (bw_request.content_len != 0U)
            bw_send_error();
        else
        {
            bw_send_ok(bw_request.command);
            bw_factory_pending = 1U;
        }
        return 1U;

    case BW_COMMAND_DEVICE_INFO:
        /* 设备信息按协议固定编码为：ID(2) + 波特率代码(1) + 版本(4) + 就绪标志(1)。 */
        if (bw_request.content_len != 0U)
            bw_send_error();
        else
        {
            device_info[0] = (uint8_t)(bw_device_id >> 8U);
            device_info[1] = (uint8_t)bw_device_id;
            device_info[2] = bw_baud_code;
            device_info[3] = BW_VERSION_MAJOR;
            device_info[4] = BW_VERSION_MINOR;
            device_info[5] = BW_VERSION_PATCH;
            device_info[6] = BW_VERSION_BUILD;
            device_info[7] = bw_ready;
            bw_send_reply(BW_TYPE_ACK,
                          bw_request.command,
                          device_info,
                          sizeof(device_info));
        }
        return 1U;

    case BW_COMMAND_GET_VERSION:
        if (bw_request.content_len != 0U)
            bw_send_error();
        else
        {
            uint8_t version[4] = {
                BW_VERSION_MAJOR,
                BW_VERSION_MINOR,
                BW_VERSION_PATCH,
                BW_VERSION_BUILD};
            bw_send_reply(BW_TYPE_ACK,
                          bw_request.command,
                          version,
                          sizeof(version));
        }
        return 1U;

    case BW_COMMAND_SET_TIME:
        /* 时间戳为大端 32 位整数，写入 RTC 后返回固定成功应答。 */
        if (bw_request.content_len != 4U)
            bw_send_error();
        else
        {
            bw_set_time(bw_get_u32(bw_request.content));
            bw_send_ok(bw_request.command);
        }
        return 1U;

    case BW_COMMAND_GET_TIME:
        if (bw_request.content_len != 0U)
            bw_send_error();
        else
        {
            value32 = bw_get_time();
            bw_content_start();
            bw_Content(BW_CONTENT_U32, &value32, 1U);
            bw_send_reply(BW_TYPE_ACK, bw_request.command, bw_content, (uint8_t)bw_content_len);
        }
        return 1U;

    case BW_COMMAND_GET_DEVICE_ID:
        if (bw_request.content_len != 0U)
            bw_send_error();
        else
        {
            bw_content_start();
            bw_Content(BW_CONTENT_U16, &bw_device_id, 1U);
            bw_send_reply(BW_TYPE_ACK, bw_request.command, bw_content, (uint8_t)bw_content_len);
        }
        return 1U;

    case BW_COMMAND_GET_BAUD:
        if (bw_request.content_len != 0U)
            bw_send_error();
        else
            bw_send_reply(BW_TYPE_ACK, bw_request.command, &bw_baud_code, 1U);
        return 1U;

    case BW_COMMAND_SET_DEVICE_ID:
        if (bw_request.content_len != 2U)
            bw_send_error();
        else
        {
            value16 = bw_get_u16(bw_request.content);
            if (bw_save_device_id(value16) == 0U)
                bw_send_error();
            else
                bw_send_ok(bw_request.command);
        }
        return 1U;

    case BW_COMMAND_SET_BAUD:
        /* 波特率切换由挂起标志驱动，确保当前成功应答仍使用旧波特率发送。 */
        if (bw_request.content_len != 1U || bw_save_baud_code(bw_request.content[0]) == 0U)
            bw_send_error();
        else
            bw_send_ok(bw_request.command);
        return 1U;

    /* ------------------------ 六路业务数据查询 ------------------------ */
    case BW_COMMAND_GET_CHANNEL_ALL:
        if (bw_request.content_len != 0U)
            bw_send_error();
        else
        {
            BW_Channel_Refresh();
            bw_content_start();
            bw_Content(BW_CONTENT_FLOAT, bw_channel_data.channel, BW_CHANNEL_COUNT);
            bw_send_reply(BW_TYPE_ACK, bw_request.command, bw_content, (uint8_t)bw_content_len);
        }
        return 1U;

    case BW_COMMAND_GET_RATIO_ALL:
        if (bw_request.content_len != 0U)
            bw_send_error();
        else
        {
            bw_content_start();
            bw_Content(BW_CONTENT_FLOAT, bw_channel_data.ratio, BW_CHANNEL_COUNT);
            bw_send_reply(BW_TYPE_ACK, bw_request.command, bw_content, (uint8_t)bw_content_len);
        }
        return 1U;

    /* ------------------------ 自动上报与 DAC ------------------------ */
    case BW_COMMAND_SET_REPORT:
        if (bw_request.content_len != 1U || bw_request.content[0] < 1U || bw_request.content[0] > 3U)
            bw_send_error();
        else
        {
            bw_report_code = bw_request.content[0];
            BW_Config_Save();
            bw_send_ok(bw_request.command);
        }
        return 1U;

    case BW_COMMAND_SET_DAC:
        /* DAC 使用 12 位无符号值，写入硬件后同步保存到配置区。 */
        if (bw_request.content_len != 2U)
            bw_send_error();
        else
        {
            value16 = bw_get_u16(bw_request.content);
            if (value16 > 4095U)
                bw_send_error();
            else
            {
                bw_dac_value = value16;
                DAC_PA4_SetValue(value16);
                BW_Config_Save();
                bw_send_ok(bw_request.command);
            }
        }
        return 1U;

    case BW_COMMAND_AUTO_START:
        /* 启动命令立即发送一帧数据，后续帧由 BW_Task 按周期发送。 */
        if (bw_request.content_len != 0U)
            bw_send_error();
        else
        {
            bw_auto_report = 1U;
            bw_last_report_ms = get_system_ms();
            ucLed[4] = 1U;
            oled_printf(0, 1, "%s", "AutoSample");
            bw_send_auto_data();
        }
        return 1U;

    case BW_COMMAND_AUTO_STOP:
        if (bw_request.content_len != 0U)
            bw_send_error();
        else
        {
            bw_auto_report = 0U;
            ucLed[4] = 0U;
            ucLed[3] = 0U;
            oled_printf(0, 1, "%s", "IDLE      ");
            bw_send_ok(bw_request.command);
        }
        return 1U;

    /* ------------------------ 休眠与升级 ------------------------ */
    case BW_COMMAND_SLEEP:
        if (bw_request.content_len != 0U)
            bw_send_error();
        else
        {
            bw_send_ok(bw_request.command);
            bw_sleep_pending = 1U;
        }
        return 1U;

    case BW_COMMAND_GET_LIMIT_ALL:
        if (bw_request.content_len != 0U)
            bw_send_error();
        else
        {
            bw_content_start();
            bw_Content(BW_CONTENT_FLOAT, bw_channel_data.limit, BW_CHANNEL_COUNT);
            bw_send_reply(BW_TYPE_ACK, bw_request.command, bw_content, (uint8_t)bw_content_len);
        }
        return 1U;

    case BW_COMMAND_UPDATE_REQUEST:
        /* APP 只写入 Bootloader 升级请求，实际升级流程由 Bootloader 接管。 */
        if (bw_request.content_len != 0U)
            bw_send_error();
        else
        {
            bw_send_ok(bw_request.command);
            bw_update_pending = 1U;
        }
        return 1U;

    case BW_COMMAND_UPDATE_PREPARE:
    case BW_COMMAND_UPDATE_EXECUTE:
        if (bw_request.content_len != 0U)
            bw_send_error();
        else
        {
            bw_send_ok(bw_request.command);
            bw_update_pending = 1U;
        } // APP只负责应答并进入Bootloader，实际收包和安装仍由Bootloader处理
        return 1U;

    /* ------------------------ 报警与历史记录 ------------------------ */
    case BW_COMMAND_ALARM_MODE:
        if (bw_request.content_len != 1U || bw_request.content[0] < 1U || bw_request.content[0] > 2U)
            bw_send_error();
        else
        {
            bw_alarm_mode = bw_request.content[0];
            BW_Alarm_Refresh();
            BW_Alarm_SaveHead();
            bw_send_ok(bw_request.command);
        }
        return 1U;

    case BW_COMMAND_GET_ALARM_STATUS:
        if (bw_request.content_len != 0U)
            bw_send_error();
        else
        {
            BW_Alarm_Refresh();
            bw_send_reply(BW_TYPE_ACK, bw_request.command, bw_channel_data.alarm, BW_CHANNEL_COUNT);
        }
        return 1U;

    case BW_COMMAND_ALARM_READ:
    case BW_COMMAND_LOG_READ:
        if (bw_request.content_len != 0U)
            bw_send_error();
        else
            bw_alarm_read_records(); // 保持初赛已测试行为：记录直接以可读文本逐行输出，不额外插入协议应答帧
        return 1U;

    case BW_COMMAND_ALARM_CLEAR:
    case BW_COMMAND_LOG_CLEAR:
        if (bw_request.content_len != 0U)
            bw_send_error();
        else
        {
            bw_alarm_index = 0U;
            bw_alarm_total = 0U;
            spi_flash_sector_erase(BW_ALARM_DATA_ADDRESS);
            BW_Alarm_Refresh();
            BW_Alarm_SaveHead();
            bw_send_ok(bw_request.command);
        }
        return 1U;

    case BW_COMMAND_ROLLBACK:
        /* 写入回滚标志后延迟复位，使本次成功应答有机会完整发送。 */
        if (bw_request.content_len != 0U)
            bw_send_error();
        else
        {
            if (!Boot_ParamLoad(&parameter))
                bw_send_error();
            else
            {
                parameter.huigun_flag = BOOT_HUIGUN_REQUEST;
                if (!Boot_ParamSave(&parameter))
                    bw_send_error();
                else
                {
                    bw_send_ok(bw_request.command);
                    bw_rollback_pending = 1U;
                }
            }
        }
        return 1U;

    default:
        return 0U;
    }
}

/**
 * @brief 处理正式比赛阶段新增的扩展命令。
 * @return 已处理返回 BW_EXTER_HANDLED；未处理返回 BW_EXTER_NOT_HANDLED。
 *
 * @note
 * 新增正式赛命令时只在此 switch 中增加 case，初赛命令继续由
 * bw_process_known_command 负责，避免两套命令处理逻辑互相覆盖。
 */
uint8_t BW_Exter(void)
{
    switch (bw_request.command)
    {
    default:
        return BW_EXTER_NOT_HANDLED; // 未处理时交回BW_Task发送统一错误应答
    }
}

/**
 * @brief 执行已发送应答后的延迟动作。
 *
 * @details
 * 恢复出厂、回滚、升级、休眠、波特率切换和软件复位都会中断当前通信，
 * 因此命令处理阶段只设置对应的 *_pending 标志，本函数在协议状态回到
 * 空闲后按顺序执行这些动作。
 */
static void bw_deferred_actions(void)
{
    BootParam_t parameter;
    uint32_t now_ms;

    /* 恢复出厂成功后再安排复位；失败时保持当前系统继续运行。 */
    if (bw_factory_pending != 0U)
    {
        bw_factory_pending = 0U;
        if (bw_factory_reset() != 0U)
            bw_reboot_pending = 1U;
    }

    /* 回滚标志已经在命令处理阶段写入 Boot 参数，此处只负责触发复位。 */
    if (bw_rollback_pending != 0U)
    {
        bw_rollback_pending = 0U;
        bw_reboot_pending = 1U;
    }

    /*
     * 进入 Bootloader 前保留当前设备 ID 和实际波特率，避免升级后通信
     * 参数丢失。保存成功后短暂等待 Flash 写入稳定，再执行系统复位。
     */
    if (bw_update_pending != 0U)
    {
        bw_update_pending = 0U;
        if (!Boot_ParamLoad(&parameter))
            Boot_ParamSetDefault(&parameter);
        parameter.device_id = bw_device_id;
        parameter.baudrate = bw_get_baudrate();
        parameter.update_state = BOOT_UPDATE_REQUESTED;
        if (Boot_ParamSave(&parameter))
        {
            delay_1ms(50U);
            NVIC_SystemReset();
        }
    }

    /*
     * 休眠期间停止自动上报；唤醒后重新记录时间基准并刷新报警状态，
     * 防止休眠期间累计的毫秒差导致立即连续触发周期任务。
     */
    if (bw_sleep_pending != 0U)
    {
        bw_sleep_pending = 0U;
        bw_auto_report = 0U;
        oled_printf(0, 1, "%s", "IDLE      ");
        sleep_mode2(BW_SLEEP_SECONDS);
        RS485_Printf("instrument wakeup");
        now_ms = get_system_ms();
        bw_last_alarm_ms = now_ms;
        bw_last_report_ms = now_ms;
        bw_heartbeat_sent = 1U;
        BW_Alarm_Refresh();
    }

    /* 当前帧发送完成后才重配 USART1，新的波特率从下一帧开始生效。 */
    if (bw_baud_pending != 0U)
    {
        bw_baud_pending = 0U;
        delay_1ms(20U);
        USART1_Init(bw_pending_baudrate, bw_data_bits, bw_stop_bits, bw_parity);
    }

    /* 复位前延迟一小段时间，给底层串口发送器留下收尾时间。 */
    if (bw_reboot_pending != 0U)
    {
        bw_reboot_pending = 0U;
        delay_1ms(BW_RESET_DELAY_MS);
        NVIC_SystemReset();
    }
}

/**
 * @brief 自定义报文应用层主任务。
 *
 * @details
 * 每次被主循环调用时依次完成：
 * 1. 处理协议层已经解析好的请求；
 * 2. 执行必须等待应答发送完成的延迟动作；
 * 3. 更新状态指示灯；
 * 4. 按 100 ms 周期扫描报警；
 * 5. 按配置周期执行自动上报。
 *
 * @note
 * 该函数依赖协议层维护 bw_state、bw_request 和发送状态；初始化完成前
 * 由 bw_ready 保护，避免硬件和 Flash 参数尚未准备好时处理报文。
 */
void BW_Task(void)
{
    uint32_t now_ms;

    /* 初始化未完成时不触碰请求和周期状态。 */
    if (bw_ready == 0U)
        return;

    /* ------------------------ 一次性请求处理 ------------------------ */
    if (bw_state == BW_STATE_REQUEST)
    {
        /* 自动上报期间仅允许停止命令，避免周期数据被普通请求打断。 */
        if (bw_auto_report != 0U && bw_request.command != BW_COMMAND_AUTO_STOP)
        {
            bw_state = BW_STATE_IDLE; // 保持初赛规则：自动上报期间只接受停止命令
        }
        else
        {
            if (bw_process_known_command() == 0U && BW_Exter() == BW_EXTER_NOT_HANDLED)
                bw_send_error();
            if (bw_state == BW_STATE_REQUEST)
                bw_state = BW_STATE_IDLE;
        }
    }

    /* 协议仍处于发送或其他非空闲状态时，延迟动作和周期任务暂不执行。 */
    if (bw_state != BW_STATE_IDLE)
        return;
    bw_deferred_actions();

    /* ------------------------ 周期性状态维护 ------------------------ */
    now_ms = get_system_ms();
    ucLed[0] = bw_auto_report != 0U ? 1U : (uint8_t)(((now_ms - bw_boot_ms) / 1000U) & 1U);

    /* 使用无符号差值比较，可正确处理系统毫秒计数器回绕。 */
    if ((uint32_t)(now_ms - bw_last_alarm_ms) >= BW_ALARM_SCAN_MS)
    {
        bw_last_alarm_ms = now_ms;
        bw_alarm_scan();
    }

    /* 自动上报同样使用时间差调度，不在任务中阻塞等待。 */
    if (bw_auto_report != 0U && (uint32_t)(now_ms - bw_last_report_ms) >= bw_report_period_ms())
    {
        bw_last_report_ms = now_ms;
        bw_send_auto_data();
    }
}

/**
 * @brief 初始化自定义报文应用层。
 *
 * @details
 * 初始化顺序为：读取设备 ID、恢复业务配置、恢复报警头信息、应用 DAC
 * 输出、刷新报警状态、解析波特率代码、建立周期任务时间基准，最后置位
 * bw_ready。只有最后一步完成后，BW_Task 才允许处理请求。
 */
void APP_Task_Init(void)
{
    BootParam_t parameter;
    uint32_t baudrate;

    /* 初始化窗口内禁止 BW_Task 使用尚未完成的全局状态。 */
    bw_ready = 0U;
    bw_device_id = BOOT_DEFAULT_DEVICE_ID;
    if (Boot_ParamLoad(&parameter) && parameter.device_id != 0U && parameter.device_id != BW_DEVICE_ID_BROADCAST)
        bw_device_id = (uint16_t)parameter.device_id;

    /* 先恢复掉电参数，再将恢复出的 DAC、阈值和报警状态应用到硬件/运行时。 */
    bw_config_load();
    bw_alarm_load();
    DAC_PA4_SetValue(bw_dac_value);
    BW_Alarm_Refresh();

    /* 将 Boot 参数中的实际波特率转换成协议对外公布的代码。 */
    baudrate = bw_get_baudrate();
    if (baudrate == 4800U)
        bw_baud_code = 0x11U;
    else if (baudrate == 9600U)
        bw_baud_code = 0x12U;
    else if (baudrate == 115200U)
        bw_baud_code = 0x14U;
    else
        bw_baud_code = 0x13U;

    /* 所有周期计时器从同一上电基准开始，避免初始化耗时造成误触发。 */
    bw_boot_ms = get_system_ms();
    bw_last_alarm_ms = bw_boot_ms;
    bw_last_report_ms = bw_boot_ms;
    bw_heartbeat_sent = 0U;
    bw_reboot_pending = 0U;
    bw_sleep_pending = 0U;
    bw_baud_pending = 0U;
    bw_update_pending = 0U;
    bw_factory_pending = 0U;
    bw_rollback_pending = 0U;
    bw_state = BW_STATE_IDLE;

    /* 全部依赖项准备完成后，最后开放应用层任务。 */
    bw_ready = 1U;
}

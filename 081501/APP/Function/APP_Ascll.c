#include "APP_Ascll.h"
#include "APP_Task.h"
#include "boot_param.h"

#define AC_ALARM_DATA_ADDRESS 0x4000U //与APP_Task共用的报警记录Flash数据区
#define AC_ALARM_RECORD_MAX 20U //与APP_Task共用的报警循环记录总数

typedef struct
{
    uint32_t time;//报警发生时的Unix时间戳
    uint8_t channel;//发生报警的统一六通道编号
    uint8_t reserved[3];//保持后续float按4字节对齐
    float limit;//报警发生时的阈值
    float value;//报警发生时的实际测量值
} AC_AlarmRecord_t;//字符串查询报警记录时使用的只读结构

uint8_t ac_auto_sample = 0U;//明文连续采集上报使能状态
uint32_t ac_interval_ms = AC_INTERVAL_DEFAULT_MS;//明文连续采集上报间隔，单位毫秒
uint32_t ac_last_sample_ms = 0U;//上一次明文连续采集上报的系统毫秒值
static const uint8_t ac_channel_map[AC_CHANNEL_COUNT] = {AC_CHANNEL_CH0, AC_CHANNEL_CH1, AC_CHANNEL_CH2, AC_CHANNEL_CH3, AC_CHANNEL_CH4, AC_CHANNEL_CH5};//把明文CH0～CH5映射到当前统一六通道

static uint8_t ac_is_leap_year(uint16_t year)//判断指定年份是否为闰年
{
    if ((year % 4U) == 0U && (year % 100U) != 0U) return 1U;
    return (year % 400U) == 0U ? 1U : 0U;
}

static uint8_t ac_month_days(uint16_t year, uint8_t month)//返回指定年份和月份的总天数
{
    static const uint8_t days[12] = {31U, 28U, 31U, 30U, 31U, 30U, 31U, 31U, 30U, 31U, 30U, 31U};

    if (month == 0U || month > 12U) return 0U;
    if (month == 2U && ac_is_leap_year(year) != 0U) return 29U;
    return days[month - 1U];
}

static void ac_send_content(void)//把当前ac_content组装成report回复并立即发送
{
    ac_Reply(ac_content);
    ac_reply_back();
}

static void ac_send_ok(void)//发送去年正式题规定的report:ok回复
{
    ac_Reply("ok");
    ac_reply_back();
}

static void ac_send_error(void)//发送赛前统一非法明文命令回复，正式题格式不同只改这里
{
    ac_Reply("error");
    ac_reply_back();
}

static void ac_append_time(void)//按YYYY-MM-DD hh:mm:ss格式把当前RTC追加到ac_content
{
    rtc_parameter_struct time;

    rtc_get_time(&time);
    ac_Content("%04u-%02u-%02u %02u:%02u:%02u", (uint16_t)(2000U + time.year), time.month, time.date, time.hour, time.minute, time.second);
}

static uint8_t ac_set_time(const char *text)//检查明文日期时间格式并设置RTC
{
    unsigned int year;
    unsigned int month;
    unsigned int date;
    unsigned int hour;
    unsigned int minute;
    unsigned int second;
    char tail;

    if (text == NULL || sscanf(text, "%u-%u-%u %u:%u:%u%c", &year, &month, &date, &hour, &minute, &second, &tail) != 6) return 0U;
    if (year < 2000U || year > 2099U || month == 0U || month > 12U || date == 0U || date > ac_month_days((uint16_t)year, (uint8_t)month) || hour > 23U || minute > 59U || second > 59U) return 0U;
    rtc_set_time((uint16_t)year, (uint8_t)month, (uint8_t)date, (uint8_t)hour, (uint8_t)minute, (uint8_t)second);
    return 1U;
}

static uint8_t ac_parse_device_id(const char *text, uint16_t *device_id)//解析0x0001或0001形式的16位设备ID
{
    char *end;
    unsigned long value;

    if (text == NULL || device_id == NULL || text[0] == '\0') return 0U;
    value = strtoul(text, &end, 0);
    if (*end != '\0' || value == 0UL || value >= BW_DEVICE_ID_BROADCAST) return 0U;
    *device_id = (uint16_t)value;
    return 1U;
}

static uint8_t ac_save_device_id(uint16_t device_id)//把明文命令设置的新设备ID保存到Boot参数区
{
    BootParam_t parameter;

    if (Boot_ParamLoad(&parameter) == false) Boot_ParamSetDefault(&parameter);
    parameter.device_id = device_id;
    if (Boot_ParamSave(&parameter) == false) return 0U;
    bw_device_id = device_id;//明文、自定义报文和Modbus立即使用同一个设备ID
    return 1U;
}

static uint8_t ac_parse_u32(const char *text, uint32_t minimum, uint32_t maximum, uint32_t *result)//解析十进制或0x开头的无符号整数并检查范围
{
    char *end;
    unsigned long value;

    if (text == NULL || result == NULL || text[0] == '\0') return 0U;
    value = strtoul(text, &end, 0);
    if (end == text || *end != '\0' || value < minimum || value > maximum) return 0U;
    *result = (uint32_t)value;
    return 1U;
}

static uint8_t ac_save_baud(uint32_t input)//接受波特率代码或实际波特率并保存，回复发送完成后再切换串口
{
    BootParam_t parameter;
    uint32_t baudrate;
    uint8_t code;

    if (input == 0x11U || input == 4800U) { code = 0x11U; baudrate = 4800U; }
    else if (input == 0x12U || input == 9600U) { code = 0x12U; baudrate = 9600U; }
    else if (input == 0x13U || input == 19200U) { code = 0x13U; baudrate = 19200U; }
    else if (input == 0x14U || input == 115200U) { code = 0x14U; baudrate = 115200U; }
    else return 0U;

    if (Boot_ParamLoad(&parameter) == false) Boot_ParamSetDefault(&parameter);
    parameter.device_id = bw_device_id;
    parameter.baudrate = baudrate;
    if (Boot_ParamSave(&parameter) == false) return 0U;
    bw_baud_code = code;
    bw_pending_baudrate = baudrate;
    bw_baud_pending = 1U;
    return 1U;
}

static void ac_clear_alarm_records(void)//清空初赛报警记录并保存新的空记录头
{
    bw_alarm_index = 0U;
    bw_alarm_total = 0U;
    spi_flash_sector_erase(AC_ALARM_DATA_ADDRESS);
    BW_Alarm_Refresh();
    BW_Alarm_SaveHead();
}

static void ac_send_alarm_records(void)//使用report字符串按从新到旧顺序上报最近十条报警记录
{
    AC_AlarmRecord_t record;
    uint8_t remaining;
    uint8_t index;
    uint32_t address;

    if (bw_alarm_total == 0U)
    {
        ac_content_start();
        ac_Content("alarm=empty");
        ac_send_content();
        return;
    }

    remaining = bw_alarm_total >= 10U ? 10U : bw_alarm_total;
    index = bw_alarm_index;
    while (remaining > 0U)
    {
        address = AC_ALARM_DATA_ADDRESS + (uint32_t)(index - 1U) * sizeof(record);
        spi_flash_buffer_read((uint8_t *)&record, address, sizeof(record));
        ac_content_start();
        ac_Content("time=%lu,ch%u,limit=%.2f,value=%.2f", record.time, record.channel, record.limit, record.value);
        ac_send_content();
        remaining--;
        index = index > 1U ? (uint8_t)(index - 1U) : AC_ALARM_RECORD_MAX;
    }
}

static uint8_t ac_factory_reset(void)//包含今年初赛业务默认参数、报警记录、设备ID和波特率
{
    BootParam_t parameter;
    uint8_t channel;

    for (channel = 0U; channel < AC_CHANNEL_COUNT; channel++)
    {
        bw_channel_data.ratio[ac_channel_map[channel]] = 1.0f;
        bw_channel_data.limit[ac_channel_map[channel]] = 100.0f;
        bw_channel_data.alarm[ac_channel_map[channel]] = 0U;
    }
    bw_dac_value = 0U;
    bw_report_code = 0x01U;
    bw_auto_report = 0U;
    bw_alarm_mode = 2U;
    ac_auto_sample = 0U;
    ac_interval_ms = AC_INTERVAL_DEFAULT_MS;
    DAC_PA4_SetValue(0U);
    BW_Config_Save();
    ac_clear_alarm_records();

    Boot_ParamSetDefault(&parameter);
    if (Boot_ParamSave(&parameter) == false) return 0U;
    bw_device_id = BOOT_DEFAULT_DEVICE_ID;
    bw_baud_code = 0x13U;
    bw_pending_baudrate = BOOT_DEFAULT_BAUDRATE;
    return 1U;
}

static uint8_t ac_parse_channel_values(const char *text, float *values, uint8_t *value_mask)//解析一个或多个chN=value参数并记录实际出现的通道
{
    uint8_t seen[AC_CHANNEL_COUNT] = {0U};
    uint8_t count = 0U;
    unsigned long channel;
    float value;
    char *end;
    const char *cursor = text;

    if (text == NULL || values == NULL || value_mask == NULL || text[0] == '\0') return 0U;
    *value_mask = 0U;
    while (*cursor != '\0')
    {
        while (*cursor == ' ') cursor++;
        if (cursor[0] != 'c' || cursor[1] != 'h') return 0U;
        cursor += 2;
        channel = strtoul(cursor, &end, 10);
        if (end == cursor || channel >= AC_CHANNEL_COUNT || *end != '=' || seen[channel] != 0U) return 0U;
        cursor = end + 1;
        value = strtof(cursor, &end);
        if (end == cursor || value != value || value < -100000.0f || value > 100000.0f) return 0U;
        values[channel] = value;
        seen[channel] = 1U;
        *value_mask = (uint8_t)(*value_mask | (uint8_t)(1U << channel));
        count++;
        cursor = end;
        while (*cursor == ' ') cursor++;
        if (*cursor == ',')
        {
            cursor++;
            if (*cursor == '\0') return 0U;
        }
        else if (*cursor != '\0') return 0U;
    }
    return count != 0U ? 1U : 0U;//兼容去年三路、今年六路以及比赛临时只修改任意一路
}

static void ac_append_values(const char *name, const float *values, uint8_t mark_alarm)//按统一顺序追加六路变比、阈值或实时数据
{
    uint8_t channel;

    for (channel = 0U; channel < AC_CHANNEL_COUNT; channel++)
    {
        if (channel != 0U) ac_Content(",");
        ac_Content("ch%u", channel);
        if (mark_alarm != 0U && bw_channel_data.alarm[ac_channel_map[channel]] != 0U) ac_Content("*");//2025正式题要求超阈值时在通道名称后添加星号
        ac_Content("%s=%.2f", name, values[ac_channel_map[channel]]);
    }
}

static void ac_append_alarm_status(void)//按CH0～CH5固定顺序追加六路当前报警状态
{
    uint8_t channel;

    for (channel = 0U; channel < AC_CHANNEL_COUNT; channel++)
    {
        if (channel != 0U) ac_Content(",");
        ac_Content("ch%u=%u", channel, bw_channel_data.alarm[ac_channel_map[channel]] != 0U ? 1U : 0U);
    }
}

static void ac_send_channel(uint8_t channel)//刷新并上报指定的一路实时采集值
{
    BW_Alarm_Refresh();
    ac_content_start();
    ac_Content("ch%u=%.2f", channel, bw_channel_data.channel[ac_channel_map[channel]]);
    ac_send_content();
}

static void ac_send_data(uint8_t with_time)//上报六路实时数据，连续采集时在最前面添加RTC时间
{
    BW_Alarm_Refresh();//刷新统一六通道实时值和报警状态
    ac_content_start();
    if (with_time != 0U)
    {
        ac_append_time();
        ac_Content(" ");
    }
    ac_append_values("", bw_channel_data.channel, 1U);
    ac_send_content();
}

static uint8_t ac_process_known_command(void)//处理去年国赛明文命令以及今年初赛全部业务的字符串等价入口
{
    BootParam_t parameter;
    uint16_t device_id;
    uint32_t value32;
    float values[AC_CHANNEL_COUNT];
    uint8_t channel;
    uint8_t value_mask;

    if (strcmp(ac_request.command, AC_COMMAND_FIND) == 0)
    {
        if (ac_request.has_content != 0U) ac_send_error();
        else { ac_content_start(); ac_Content("device_id=0x%04X", bw_device_id); ac_send_content(); }
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_REBOOT) == 0)
    {
        if (ac_request.has_content != 0U) ac_send_error();
        else { ac_send_ok(); bw_reboot_pending = 1U; }
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_FACTORY_RESET) == 0)
    {
        if (ac_request.has_content != 0U || ac_factory_reset() == 0U) ac_send_error();
        else { ac_send_ok(); bw_reboot_pending = 1U; }
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_GET_DEVICE_INFO) == 0)
    {
        if (ac_request.has_content != 0U) ac_send_error();
        else
        {
            ac_content_start();
            ac_Content("device_id=0x%04X,baud=%lu,version=%u.%u.%u.%u,ready=%u", bw_device_id, bw_get_baudrate(), BW_VERSION_MAJOR, BW_VERSION_MINOR, BW_VERSION_PATCH, BW_VERSION_BUILD, bw_ready);
            ac_send_content();
        }
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_GET_VERSION) == 0)
    {
        if (ac_request.has_content != 0U) ac_send_error();
        else { ac_content_start(); ac_Content("version=%u.%u.%u.%u", BW_VERSION_MAJOR, BW_VERSION_MINOR, BW_VERSION_PATCH, BW_VERSION_BUILD); ac_send_content(); }
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_GET_DEVICE_ID) == 0)
    {
        if (ac_request.has_content != 0U) ac_send_error();
        else { ac_content_start(); ac_Content("device_id=0x%04X", bw_device_id); ac_send_content(); }
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_SET_DEVICE_ID) == 0)
    {
        if (ac_request.has_content == 0U || ac_parse_device_id(ac_request.content, &device_id) == 0U || ac_save_device_id(device_id) == 0U) ac_send_error();
        else ac_send_ok();
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_GET_RTC) == 0)
    {
        if (ac_request.has_content != 0U) ac_send_error();
        else { ac_content_start(); ac_Content("currentTime="); ac_append_time(); ac_send_content(); }
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_SET_RTC) == 0)
    {
        if (ac_request.has_content == 0U || ac_set_time(ac_request.content) == 0U) ac_send_error();
        else ac_send_ok();
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_GET_TIME) == 0)
    {
        if (ac_request.has_content != 0U) ac_send_error();
        else { ac_content_start(); ac_Content("time=%lu", bw_get_time()); ac_send_content(); }
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_SET_TIME) == 0)
    {
        if (ac_request.has_content == 0U || ac_parse_u32(ac_request.content, 0U, 0xFFFFFFFFUL, &value32) == 0U) ac_send_error();
        else { bw_set_time(value32); ac_send_ok(); }
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_GET_BAUD) == 0)
    {
        if (ac_request.has_content != 0U) ac_send_error();
        else { ac_content_start(); ac_Content("baud_code=0x%02X,baudrate=%lu", bw_baud_code, bw_get_baudrate()); ac_send_content(); }
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_SET_BAUD) == 0)
    {
        if (ac_request.has_content == 0U || ac_parse_u32(ac_request.content, 0U, 115200U, &value32) == 0U || ac_save_baud(value32) == 0U) ac_send_error();
        else ac_send_ok();
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_SET_RATIO) == 0)
    {
        if (ac_request.has_content == 0U || ac_parse_channel_values(ac_request.content, values, &value_mask) == 0U) ac_send_error();
        else
        {
            for (channel = 0U; channel < AC_CHANNEL_COUNT; channel++)
            {
                if ((value_mask & (uint8_t)(1U << channel)) != 0U && (!(values[channel] > 0.0f) || values[channel] > 1000.0f)) { ac_send_error(); return 1U; }
            }
            for (channel = 0U; channel < AC_CHANNEL_COUNT; channel++)
            {
                if ((value_mask & (uint8_t)(1U << channel)) != 0U) bw_channel_data.ratio[ac_channel_map[channel]] = values[channel];
            }
            BW_Channel_Refresh();
            BW_Config_Save();
            ac_send_ok();
        }
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_GET_RATIO) == 0)
    {
        if (ac_request.has_content != 0U) ac_send_error();
        else { ac_content_start(); ac_append_values("ratio", bw_channel_data.ratio, 0U); ac_send_content(); }
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_GET_DATA) == 0)
    {
        if (ac_request.has_content != 0U) ac_send_error();
        else ac_send_data(0U);
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_GET_CHANNEL) == 0)
    {
        if (ac_request.has_content == 0U || ac_parse_u32(ac_request.content, 0U, AC_CHANNEL_COUNT - 1U, &value32) == 0U) ac_send_error();
        else ac_send_channel((uint8_t)value32);
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_START_SAMPLE) == 0)
    {
        if (ac_request.has_content != 0U) ac_send_error();
        else { ac_auto_sample = 1U; ac_last_sample_ms = get_system_ms(); ac_send_data(1U); }
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_STOP_SAMPLE) == 0)
    {
        if (ac_request.has_content != 0U) ac_send_error();
        else { ac_auto_sample = 0U; ac_send_ok(); }
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_SET_LIMIT) == 0)
    {
        if (ac_request.has_content == 0U || ac_parse_channel_values(ac_request.content, values, &value_mask) == 0U) ac_send_error();
        else
        {
            for (channel = 0U; channel < AC_CHANNEL_COUNT; channel++)
            {
                if ((value_mask & (uint8_t)(1U << channel)) != 0U)
                {
                    bw_channel_data.limit[ac_channel_map[channel]] = values[channel];
                    bw_channel_data.alarm[ac_channel_map[channel]] = 0U;
                }
            }
            BW_Alarm_Refresh();
            BW_Config_Save();
            ac_send_ok();
        }
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_GET_LIMIT) == 0)
    {
        if (ac_request.has_content != 0U) ac_send_error();
        else { ac_content_start(); ac_append_values("limit", bw_channel_data.limit, 0U); ac_send_content(); }
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_SET_INTERVAL) == 0)
    {
        if (ac_request.has_content == 0U || ac_parse_u32(ac_request.content, AC_INTERVAL_MIN_MS, AC_INTERVAL_MAX_MS, &value32) == 0U) ac_send_error();
        else { ac_interval_ms = value32; ac_send_ok(); }
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_GET_INTERVAL) == 0)
    {
        if (ac_request.has_content != 0U) ac_send_error();
        else { ac_content_start(); ac_Content("interval=%lu", ac_interval_ms); ac_send_content(); }
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_GET_REPORT) == 0)
    {
        if (ac_request.has_content != 0U) ac_send_error();
        else { ac_content_start(); ac_Content("report_code=%u", bw_report_code); ac_send_content(); }
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_SET_REPORT) == 0)
    {
        if (ac_request.has_content == 0U || ac_parse_u32(ac_request.content, 1U, 3U, &value32) == 0U) ac_send_error();
        else { bw_report_code = (uint8_t)value32; BW_Config_Save(); ac_send_ok(); }
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_GET_DAC) == 0)
    {
        if (ac_request.has_content != 0U) ac_send_error();
        else { ac_content_start(); ac_Content("dac=%u", bw_dac_value); ac_send_content(); }
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_SET_DAC) == 0)
    {
        if (ac_request.has_content == 0U || ac_parse_u32(ac_request.content, 0U, 4095U, &value32) == 0U) ac_send_error();
        else { bw_dac_value = (uint16_t)value32; DAC_PA4_SetValue(bw_dac_value); BW_Config_Save(); ac_send_ok(); }
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_SLEEP) == 0)
    {
        if (ac_request.has_content != 0U) ac_send_error();
        else { ac_send_ok(); bw_sleep_pending = 1U; }
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_UPDATE_REQUEST) == 0 || strcmp(ac_request.command, AC_COMMAND_UPDATE_PREPARE) == 0 || strcmp(ac_request.command, AC_COMMAND_UPDATE_EXECUTE) == 0)
    {
        if (ac_request.has_content != 0U) ac_send_error();
        else { ac_send_ok(); bw_update_pending = 1U; }
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_GET_ALARM_MODE) == 0)
    {
        if (ac_request.has_content != 0U) ac_send_error();
        else { ac_content_start(); ac_Content("alarm_mode=%u", bw_alarm_mode); ac_send_content(); }
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_SET_ALARM_MODE) == 0)
    {
        if (ac_request.has_content == 0U || ac_parse_u32(ac_request.content, 1U, 2U, &value32) == 0U) ac_send_error();
        else { bw_alarm_mode = (uint8_t)value32; BW_Alarm_Refresh(); BW_Alarm_SaveHead(); ac_send_ok(); }
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_GET_ALARM_STATUS) == 0)
    {
        if (ac_request.has_content != 0U) ac_send_error();
        else { BW_Alarm_Refresh(); ac_content_start(); ac_append_alarm_status(); ac_send_content(); }
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_READ_ALARM) == 0 || strcmp(ac_request.command, AC_COMMAND_READ_LOG) == 0)
    {
        if (ac_request.has_content != 0U) ac_send_error();
        else ac_send_alarm_records();
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_CLEAR_ALARM) == 0 || strcmp(ac_request.command, AC_COMMAND_CLEAR_LOG) == 0)
    {
        if (ac_request.has_content != 0U) ac_send_error();
        else { ac_clear_alarm_records(); ac_send_ok(); }
        return 1U;
    }

    if (strcmp(ac_request.command, AC_COMMAND_ROLLBACK) == 0)
    {
        if (ac_request.has_content != 0U || Boot_ParamLoad(&parameter) == false)
        {
            ac_send_error();
        }
        else
        {
            parameter.huigun_flag = BOOT_HUIGUN_REQUEST;
            if (Boot_ParamSave(&parameter) == false) ac_send_error();
            else { ac_send_ok(); bw_reboot_pending = 1U; }
        }
        return 1U;
    }

    return 0U;
}

uint8_t AC_Exter(void)//正式比赛新增明文命令只在这里增加判断和回复内容
{
    return AC_EXTER_NOT_HANDLED;//当前没有虚构正式题未公布的字符串命令
}

void AC_Task(void)//处理已解析明文请求并维护连续采集上报
{
    uint32_t now_ms;

    if (ac_state == AC_STATE_REQUEST)
    {
        if (ac_process_known_command() == 0U && AC_Exter() == AC_EXTER_NOT_HANDLED) ac_send_error();
        if (ac_state == AC_STATE_REQUEST) ac_state = AC_STATE_IDLE;
    }

    now_ms = get_system_ms();
    if (ac_auto_sample != 0U && (uint32_t)(now_ms - ac_last_sample_ms) >= ac_interval_ms)
    {
        ac_last_sample_ms = now_ms;
        ac_send_data(1U);
    }
}

void APP_Ascll_Init(void)//初始化明文字符串业务状态
{
    ac_auto_sample = 0U;
    ac_interval_ms = AC_INTERVAL_DEFAULT_MS;
    ac_last_sample_ms = get_system_ms();
    ac_state = AC_STATE_IDLE;
    ac_jiexi_len = 0U;
    ac_content_len = 0U;
    ac_reply_len = 0U;
    memset(&ac_request, 0, sizeof(ac_request));
}

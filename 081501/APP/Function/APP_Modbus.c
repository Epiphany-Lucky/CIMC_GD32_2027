#include "APP_Modbus.h"
#include "APP_Task.h"

MD_Data_t md_data;//当前全部Modbus业务数据

static const uint8_t app_md_channel_data_index[APP_MD_EXPOSED_CHANNEL_COUNT] =
{
    BW_CHANNEL_SAMPLE_VOLTAGE1,
    BW_CHANNEL_SAMPLE_VOLTAGE2,
    BW_CHANNEL_CURRENT
};//决赛CH0=电压1、CH1=电压2、CH2=电流

static const uint16_t app_md_ir_channel_address[APP_MD_EXPOSED_CHANNEL_COUNT] =
{
    APP_MD_IR_CH0,
    APP_MD_IR_CH1,
    APP_MD_IR_CH2
};

static const uint16_t app_md_hr_ratio_address[APP_MD_EXPOSED_CHANNEL_COUNT] =
{
    APP_MD_HR_RATIO_SAMPLE_VOLTAGE1,
    APP_MD_HR_RATIO_SAMPLE_VOLTAGE2,
    APP_MD_HR_RATIO_CURRENT
};

static const uint16_t app_md_hr_limit_address[APP_MD_EXPOSED_CHANNEL_COUNT] =
{
    APP_MD_HR_LIMIT_SAMPLE_VOLTAGE1,
    APP_MD_HR_LIMIT_SAMPLE_VOLTAGE2,
    APP_MD_HR_LIMIT_CURRENT
};

static const uint16_t app_md_di_alarm_address[APP_MD_CHANNEL_COUNT] =
{
    APP_MD_DI_ALARM0,
    APP_MD_DI_ALARM1,
    APP_MD_DI_ALARM2,
    APP_MD_DI_ALARM3,
    APP_MD_DI_ALARM4,
    APP_MD_DI_ALARM5
};//六路报警离散输入地址，不要求连续

static const uint16_t app_md_coil_clear_alarm_address[APP_MD_CHANNEL_COUNT] =
{
    APP_MD_COIL_CLEAR_ALARM0,
    APP_MD_COIL_CLEAR_ALARM1,
    APP_MD_COIL_CLEAR_ALARM2,
    APP_MD_COIL_CLEAR_ALARM3,
    APP_MD_COIL_CLEAR_ALARM4,
    APP_MD_COIL_CLEAR_ALARM5
};//六路清除报警线圈地址，不要求连续

void APP_Modbus_Init(void)//初始化Modbus从机地址、业务默认值和四类数据区
{
    uint16_t i;

    memset(&md_data, 0, sizeof(md_data));//清除上电前残留的Modbus业务数据
    memset(md_coils, 0, sizeof(md_coils));//清空线圈区
    memset(md_discrete_inputs, 0, sizeof(md_discrete_inputs));//清空离散输入区
    memset(md_holding_registers, 0, sizeof(md_holding_registers));//清空保持寄存器区
    memset(md_input_registers, 0, sizeof(md_input_registers));//清空输入寄存器区
    md_address = APP_MD_SLAVE_ADDRESS_DEFAULT;//装入赛前默认从机地址

    for (i = 0U; i < APP_MD_CHANNEL_COUNT; i++)
    {
        md_data.ratio[i] = bw_channel_data.ratio[i];//沿用APP_Task从Flash加载的同通道变比
        md_data.limit[i] = bw_channel_data.limit[i];//沿用APP_Task从Flash加载的同通道阈值
        md_data.alarm[i] = bw_channel_data.alarm[i];//沿用APP_Task中同通道报警状态
    }
    md_data.dac_value = bw_dac_value;//沿用APP_Task从Flash加载的DAC设定值
    md_data.report_code = bw_report_code;//沿用APP_Task从Flash加载的自动上报周期
    md_data.alarm_mode = bw_alarm_mode;//沿用APP_Task从Flash加载的报警模式

    md_data.sleep_seconds = APP_MD_SLEEP_SECONDS_DEFAULT;
    md_data.heartbeat_seconds = APP_MD_HEARTBEAT_SECONDS_DEFAULT;
    md_data.channel_enable_mask = APP_MD_CHANNEL_MASK_DEFAULT;
    md_data.alarm_enable_mask = APP_MD_CHANNEL_MASK_DEFAULT;
    md_data.alarm_scan_ms = APP_MD_ALARM_SCAN_MS_DEFAULT;
    md_data.report_data_mask = APP_MD_CHANNEL_MASK_DEFAULT;
    md_data.alarm_enable = 1U;
    md_data.sampling_enable = 1U;
    md_data.dac_enable = 1U;
    md_ji_cun_qi_maker();//立即生成首份寄存器数据，启动后无需等待20ms调度
}

void MD_Exception(uint8_t function, uint8_t exception)//组装并发送标准Modbus异常响应
{
    md_content_start();//清空上一次回复内容
    md_Content(MD_CONTENT_U8, &exception, 1U);//异常响应内容只有一个异常码
    md_Reply((uint8_t)(function | 0x80U), md_content, md_content_len);//异常功能码等于原功能码加0x80
    md_reply_back();//发送标准二进制Modbus RTU异常响应
}

void md_ji_cun_qi_maker(void)//刷新四类Modbus数据区，供调度器周期调用
{
    uint16_t i;
    uint16_t record_address;
    uint8_t data_index;
    rtc_parameter_struct rtc;

    BW_Channel_Refresh();//先让报文业务按同一顺序刷新六路硬件实时值
    for (i = 0U; i < APP_MD_CHANNEL_COUNT; i++)
    {
        md_data.channel[i] = bw_channel_data.channel[i];//同步同一通道实时测量值
        md_data.ratio[i] = bw_channel_data.ratio[i];//同步同一通道变比
        md_data.limit[i] = bw_channel_data.limit[i];//同步同一通道报警阈值
        md_data.alarm[i] = bw_channel_data.alarm[i];//同步同一通道报警状态
    }

    md_data.time = bw_get_time();//同步当前RTC时间
    md_data.uptime = bw_ready != 0U ? (get_system_ms() - bw_boot_ms) / 1000U : 0U;//计算本次运行秒数
    md_data.device_id = bw_device_id;//同步初赛自定义报文设备ID
    md_data.slave_address = md_address;//同步Modbus从机地址
    if (bw_get_baudrate() == 4800U) md_data.baud_code = 0U;
    else if (bw_get_baudrate() == 9600U) md_data.baud_code = 1U;
    else md_data.baud_code = 2U;
    md_data.data_bits = bw_data_bits;
    md_data.stop_bits = bw_stop_bits;
    md_data.parity = bw_parity;
    rtc_get_time(&rtc);
    md_data.year = (uint16_t)(2000U + rtc.year);
    md_data.month = rtc.month;
    md_data.day = rtc.date;
    md_data.hour = rtc.hour;
    md_data.minute = rtc.minute;
    md_data.second = rtc.second;
    md_data.dac_value = bw_dac_value;//同步当前DAC设定值
    md_data.report_code = bw_report_code;//同步自动上报周期代码
    md_data.alarm_mode = bw_alarm_mode;//同步报警模式
    md_data.version01 = (uint16_t)((APP_MD_VERSION_MAJOR << 8U) | APP_MD_VERSION_MINOR);//组合主版本号和次版本号
    md_data.version23 = (uint16_t)((APP_MD_VERSION_PATCH << 8U) | APP_MD_VERSION_BUILD);//组合修订版本号和编译版本号
    md_data.alarm_total = bw_alarm_total;//同步报警记录总数
    md_data.alarm_index = bw_alarm_index;//同步最新报警记录编号
    md_data.device_state = bw_ready != 0U ? 1U : 0U;//0表示初始化中，1表示正常运行
    md_data.update_state = bw_update_pending;//同步升级请求状态
    md_data.auto_report = bw_auto_report;//同步自动上报状态
    md_data.heartbeat = bw_heartbeat_sent;//同步一次性心跳是否已经发送
    md_data.device_running = bw_ready;//同步设备运行状态
    md_data.sampling_ready = bw_ready;//当前ADC轮询运行后视为采样数据可用
    md_data.update_pending = bw_update_pending;//同步等待升级状态
    md_data.sleeping = bw_sleep_pending;//同步休眠请求状态

    md_exchange(MD_AREA_INPUT, APP_MD_IR_YEAR, MD_EXCHANGE_U16, &md_data.year, 1U);
    md_exchange(MD_AREA_INPUT, APP_MD_IR_MONTH, MD_EXCHANGE_U16, &md_data.month, 1U);
    md_exchange(MD_AREA_INPUT, APP_MD_IR_DAY, MD_EXCHANGE_U16, &md_data.day, 1U);
    md_exchange(MD_AREA_INPUT, APP_MD_IR_HOUR, MD_EXCHANGE_U16, &md_data.hour, 1U);
    md_exchange(MD_AREA_INPUT, APP_MD_IR_MINUTE, MD_EXCHANGE_U16, &md_data.minute, 1U);
    md_exchange(MD_AREA_INPUT, APP_MD_IR_SECOND, MD_EXCHANGE_U16, &md_data.second, 1U);
    for (i = 0U; i < APP_MD_EXPOSED_CHANNEL_COUNT; i++)
    {
        data_index = app_md_channel_data_index[i];
        md_exchange(MD_AREA_INPUT, app_md_ir_channel_address[i], MD_EXCHANGE_FLOAT, &md_data.channel[data_index], 1U);
    }
    md_exchange(MD_AREA_INPUT, APP_MD_IR_TIME, MD_EXCHANGE_U32, &md_data.time, 1U);//写入当前时间
    md_exchange(MD_AREA_INPUT, APP_MD_IR_UPTIME, MD_EXCHANGE_U32, &md_data.uptime, 1U);//写入运行时间
    md_exchange(MD_AREA_INPUT, APP_MD_IR_DEVICE_ID, MD_EXCHANGE_U16, &md_data.device_id, 1U);//写入设备ID
    md_exchange(MD_AREA_INPUT, APP_MD_IR_BAUD_CODE, MD_EXCHANGE_U16, &md_data.baud_code, 1U);//写入波特率代码
    md_exchange(MD_AREA_INPUT, APP_MD_IR_VERSION01, MD_EXCHANGE_U16, &md_data.version01, 1U);//写入前两级版本号
    md_exchange(MD_AREA_INPUT, APP_MD_IR_VERSION23, MD_EXCHANGE_U16, &md_data.version23, 1U);//写入后两级版本号
    md_exchange(MD_AREA_INPUT, APP_MD_IR_ALARM_TOTAL, MD_EXCHANGE_U16, &md_data.alarm_total, 1U);//写入报警记录总数
    md_exchange(MD_AREA_INPUT, APP_MD_IR_ALARM_INDEX, MD_EXCHANGE_U16, &md_data.alarm_index, 1U);//写入最新报警编号
    md_exchange(MD_AREA_INPUT, APP_MD_IR_DEVICE_STATE, MD_EXCHANGE_U16, &md_data.device_state, 1U);//写入设备状态
    md_exchange(MD_AREA_INPUT, APP_MD_IR_LAST_ERROR, MD_EXCHANGE_U16, &md_data.last_error, 1U);//写入最近错误代码
    md_exchange(MD_AREA_INPUT, APP_MD_IR_REPORT_STATE, MD_EXCHANGE_U8, &md_data.auto_report, 1U);//写入自动上报状态
    md_exchange(MD_AREA_INPUT, APP_MD_IR_UPDATE_STATE, MD_EXCHANGE_U16, &md_data.update_state, 1U);//写入升级状态
    md_exchange(MD_AREA_INPUT, APP_MD_IR_RESET_REASON, MD_EXCHANGE_U16, &md_data.reset_reason, 1U);//写入复位原因
    md_exchange(MD_AREA_INPUT, APP_MD_IR_SLAVE_ADDRESS, MD_EXCHANGE_U16, &md_data.slave_address, 1U);//写入Modbus从机地址

    for (i = 0U; i < APP_MD_IR_ALARM_RECORD_COUNT; i++)
    {
        record_address = (uint16_t)(APP_MD_IR_ALARM_RECORD_BASE + i * APP_MD_IR_ALARM_RECORD_STRIDE);
        md_exchange(MD_AREA_INPUT, record_address + APP_MD_IR_ALARM_TIME_OFFSET, MD_EXCHANGE_U32, &md_data.alarm_record[i].time, 1U);//写入报警时间
        md_exchange(MD_AREA_INPUT, record_address + APP_MD_IR_ALARM_CHANNEL_OFFSET, MD_EXCHANGE_U16, &md_data.alarm_record[i].channel, 1U);//写入报警通道
        md_exchange(MD_AREA_INPUT, record_address + APP_MD_IR_ALARM_LIMIT_OFFSET, MD_EXCHANGE_FLOAT, &md_data.alarm_record[i].limit, 1U);//写入报警阈值
        md_exchange(MD_AREA_INPUT, record_address + APP_MD_IR_ALARM_VALUE_OFFSET, MD_EXCHANGE_FLOAT, &md_data.alarm_record[i].value, 1U);//写入报警测量值
    }

    for (i = 0U; i < APP_MD_EXPOSED_CHANNEL_COUNT; i++)
    {
        data_index = app_md_channel_data_index[i];
        md_exchange(MD_AREA_HOLDING, app_md_hr_ratio_address[i], MD_EXCHANGE_FLOAT, &md_data.ratio[data_index], 1U);
        md_exchange(MD_AREA_HOLDING, app_md_hr_limit_address[i], MD_EXCHANGE_FLOAT, &md_data.limit[data_index], 1U);
    }
    md_exchange(MD_AREA_HOLDING, APP_MD_HR_REPORT_CODE, MD_EXCHANGE_U16, &md_data.report_code, 1U);//写入自动上报周期代码
    md_exchange(MD_AREA_HOLDING, APP_MD_HR_DAC_VALUE, MD_EXCHANGE_U16, &md_data.dac_value, 1U);//写入DAC设定值
    md_exchange(MD_AREA_HOLDING, APP_MD_HR_ALARM_MODE, MD_EXCHANGE_U16, &md_data.alarm_mode, 1U);//写入报警模式
    md_exchange(MD_AREA_HOLDING, APP_MD_HR_DEVICE_ID, MD_EXCHANGE_U16, &md_data.device_id, 1U);//写入设备ID
    md_exchange(MD_AREA_HOLDING, APP_MD_HR_SLAVE_ADDRESS, MD_EXCHANGE_U16, &md_data.slave_address, 1U);//写入从机地址
    md_exchange(MD_AREA_HOLDING, APP_MD_HR_BAUD_CODE, MD_EXCHANGE_U16, &md_data.baud_code, 1U);//写入波特率代码
    md_exchange(MD_AREA_HOLDING, APP_MD_HR_DATA_BITS, MD_EXCHANGE_U16, &md_data.data_bits, 1U);
    md_exchange(MD_AREA_HOLDING, APP_MD_HR_STOP_BITS, MD_EXCHANGE_U16, &md_data.stop_bits, 1U);
    md_exchange(MD_AREA_HOLDING, APP_MD_HR_PARITY, MD_EXCHANGE_U16, &md_data.parity, 1U);
    md_exchange(MD_AREA_HOLDING, APP_MD_HR_TIME, MD_EXCHANGE_U32, &md_data.time, 1U);//写入设备时间
    md_exchange(MD_AREA_HOLDING, APP_MD_HR_SLEEP_SECONDS, MD_EXCHANGE_U16, &md_data.sleep_seconds, 1U);//写入休眠时间
    md_exchange(MD_AREA_HOLDING, APP_MD_HR_HEARTBEAT_SECONDS, MD_EXCHANGE_U16, &md_data.heartbeat_seconds, 1U);//写入心跳周期
    md_exchange(MD_AREA_HOLDING, APP_MD_HR_CHANNEL_ENABLE_MASK, MD_EXCHANGE_U16, &md_data.channel_enable_mask, 1U);//写入通道使能位
    md_exchange(MD_AREA_HOLDING, APP_MD_HR_ALARM_ENABLE_MASK, MD_EXCHANGE_U16, &md_data.alarm_enable_mask, 1U);//写入报警使能位
    md_exchange(MD_AREA_HOLDING, APP_MD_HR_ALARM_SCAN_MS, MD_EXCHANGE_U16, &md_data.alarm_scan_ms, 1U);//写入报警扫描周期
    md_exchange(MD_AREA_HOLDING, APP_MD_HR_REPORT_DATA_MASK, MD_EXCHANGE_U16, &md_data.report_data_mask, 1U);//写入自动上报通道选择位

    md_exchange(MD_AREA_COIL, APP_MD_COIL_AUTO_REPORT_ENABLE, MD_EXCHANGE_BITS, &md_data.auto_report, 1U);//刷新自动上报状态型线圈
    md_exchange(MD_AREA_COIL, APP_MD_COIL_HEARTBEAT_ENABLE, MD_EXCHANGE_BITS, &md_data.heartbeat, 1U);//刷新心跳状态型线圈
    md_exchange(MD_AREA_COIL, APP_MD_COIL_ALARM_ENABLE, MD_EXCHANGE_BITS, &md_data.alarm_enable, 1U);//刷新报警使能状态型线圈
    md_exchange(MD_AREA_COIL, APP_MD_COIL_SAMPLING_ENABLE, MD_EXCHANGE_BITS, &md_data.sampling_enable, 1U);//刷新采样使能状态型线圈
    md_exchange(MD_AREA_COIL, APP_MD_COIL_DAC_ENABLE, MD_EXCHANGE_BITS, &md_data.dac_enable, 1U);//刷新DAC使能状态型线圈

    for (i = 0U; i < APP_MD_CHANNEL_COUNT; i++)
    {
        md_exchange(MD_AREA_DISCRETE, app_md_di_alarm_address[i], MD_EXCHANGE_BITS, &md_data.alarm[i], 1U);//按每路独立宏地址写入报警状态
    }
    md_exchange(MD_AREA_DISCRETE, APP_MD_DI_DEVICE_RUNNING, MD_EXCHANGE_BITS, &md_data.device_running, 1U);//写入设备运行状态
    md_exchange(MD_AREA_DISCRETE, APP_MD_DI_AUTO_REPORT_ACTIVE, MD_EXCHANGE_BITS, &md_data.auto_report, 1U);//写入自动上报状态
    md_exchange(MD_AREA_DISCRETE, APP_MD_DI_HEARTBEAT_ACTIVE, MD_EXCHANGE_BITS, &md_data.heartbeat, 1U);//写入心跳状态
    md_exchange(MD_AREA_DISCRETE, APP_MD_DI_SAMPLING_READY, MD_EXCHANGE_BITS, &md_data.sampling_ready, 1U);//写入采样准备状态
    md_exchange(MD_AREA_DISCRETE, APP_MD_DI_UPDATE_PENDING, MD_EXCHANGE_BITS, &md_data.update_pending, 1U);//写入升级等待状态
    md_exchange(MD_AREA_DISCRETE, APP_MD_DI_SLEEPING, MD_EXCHANGE_BITS, &md_data.sleeping, 1U);//写入休眠状态
    md_exchange(MD_AREA_DISCRETE, APP_MD_DI_FLASH_READY, MD_EXCHANGE_BITS, &md_data.flash_ready, 1U);//写入Flash状态
    md_exchange(MD_AREA_DISCRETE, APP_MD_DI_CONFIG_SAVED, MD_EXCHANGE_BITS, &md_data.config_saved, 1U);//写入参数保存状态
    md_exchange(MD_AREA_DISCRETE, APP_MD_DI_HARDWARE_FAULT, MD_EXCHANGE_BITS, &md_data.hardware_fault, 1U);//写入硬件故障状态
    md_exchange(MD_AREA_DISCRETE, APP_MD_DI_COMMUNICATION_ACTIVE, MD_EXCHANGE_BITS, &md_data.communication_active, 1U);//写入通信状态
}
//处理正式题新增功能码，成功返回0，异常返回异常码，未处理返回0xFF
uint8_t MD_Exter(void)
{
    switch (md_request.function)//比赛出现新功能码时只需在这里增加case
    {
        case 0x41U://赛前练习功能码：直接读取采样板电压1
            if (md_request.data_len != 0U || md_jiexi_len != 4U) return MD_EX_ILLEGAL_VALUE;
            md_Content(MD_CONTENT_FLOAT, &md_data.channel[1], 1U);//响应内容为一个32位float，不额外添加字节计数
            return APP_MD_EXTER_OK;

        default:
            return APP_MD_EXTER_NOT_HANDLED;//交回MD_Task产生非法功能码异常01
    }
}

void MD_Write_Exter(void)//处理标准写功能码写入正式题新增寄存器或线圈后的业务动作
{
    switch (md_request.function)//先区分写入的是线圈还是保持寄存器
    {
        case MD_FC_WRITE_SINGLE_COIL:
        case MD_FC_WRITE_MULTIPLE_COILS:
            switch (md_request.write_address)//比赛新增动作时在这里按线圈起始地址增加case
            {
                default:
                    break;
            }
            break;

        case MD_FC_WRITE_SINGLE_REGISTER:
        case MD_FC_WRITE_MULTIPLE_REGISTERS:
        case MD_FC_READ_WRITE_MULTIPLE_REGISTERS:
            switch (md_request.write_address)//比赛新增参数或硬件动作时在这里按保持寄存器起始地址增加case
            {
                default:
                    break;
            }
            break;

        default:
            break;
    }
}

uint8_t MD_Task(void)//识别并处理一次Modbus请求，是Modbus返回1，不是Modbus返回0
{
    const uint8_t *bit_array = 0;//读取功能码当前使用的位数据区
    const uint16_t *register_array = 0;//读取功能码当前使用的寄存器数据区
    uint8_t coil_candidate[APP_MD_COIL_USED_COUNT];//批量写线圈的临时区，验证完成后统一提交
    uint16_t holding_candidate[APP_MD_HOLDING_USED_COUNT];//写保持寄存器的临时区，验证完成后统一提交
    uint16_t area_count = 0U;//当前数据区允许访问的数量
    uint16_t address = 0U;//当前操作起始地址
    uint16_t quantity = 0U;//当前操作数量
    uint16_t read_address = 0U;//0x17读取起始地址
    uint16_t read_quantity = 0U;//0x17读取数量
    uint16_t i;
    uint16_t value;
    uint16_t old_device_id;
    uint16_t old_dac_value;
    uint16_t old_baud_code;
    uint16_t old_data_bits;
    uint16_t old_stop_bits;
    uint16_t old_parity;
    uint16_t old_slave_address;
    uint16_t old_time_word0;
    uint16_t old_time_word1;
    uint16_t ratio_address;
    uint16_t limit_address;
    uint8_t channel_data_index;
    uint16_t pending_slave_address = 0U;//回复发送完成后才启用的新从机地址
    uint32_t value32;
    float value_float;
    uint8_t byte_count = 0U;//正常读响应的数据字节数
    uint8_t exception = 0U;//异常码，0表示没有异常
    uint8_t reply_ready = 0U;//正常响应是否已经组装完成
    uint8_t broadcast;//是否为地址0广播请求
    uint8_t holding_changed = 0U;//保持寄存器是否成功写入
    uint8_t coil_changed = 0U;//线圈是否成功写入
    uint8_t save_cf = 0U;//是否需要保存变比、阈值或DAC参数
    uint8_t save_boot = 0U;//是否需要保存设备ID或波特率
    BootParam_t boot_param;

    if (md_jie_xi() == 0U)//不是合法的本机Modbus RTU请求
    {
        return 0U;//保留串口数据，之后仍可交给初赛自定义报文处理
    }

    RS485_Flag = 0U;//合法Modbus已经复制到md_jiexi，释放本次串口接收标志
    RS485_Len = 0U;//清除本次串口接收长度
    broadcast = md_request.address == 0U ? 1U : 0U;//地址0为广播，只执行允许的写操作且不回复
    md_content_start();//开始组装本次正常响应内容

    for (i = 0U; i < APP_MD_HOLDING_USED_COUNT; i++)
    {
        holding_candidate[i] = md_holding_registers[i];//保存写入前的保持寄存器快照
    }

    for (i = 0U; i < APP_MD_COIL_USED_COUNT; i++)
    {
        coil_candidate[i] = md_coils[i];//保存写入前的线圈快照
    }

    old_device_id = md_data.device_id;
    old_dac_value = md_data.dac_value;
    old_baud_code = md_data.baud_code;
    old_data_bits = md_data.data_bits;
    old_stop_bits = md_data.stop_bits;
    old_parity = md_data.parity;
    old_slave_address = md_data.slave_address;
    old_time_word0 = md_holding_registers[APP_MD_HR_TIME];
    old_time_word1 = md_holding_registers[APP_MD_HR_TIME + 1U];

    switch (md_request.function)//根据标准功能码处理本次请求
    {
        case MD_FC_READ_COILS://0x01读取线圈
        case MD_FC_READ_DISCRETE_INPUTS://0x02读取离散输入
            if (broadcast != 0U)//广播读请求保持静默且不执行
            {
                break;
            }

            address = md_request.read_address;
            quantity = md_request.read_quantity;

            if (md_request.data_len != 4U || quantity == 0U || quantity > 2000U)
            {
                exception = MD_EX_ILLEGAL_VALUE;
                break;
            }

            if (md_request.function == MD_FC_READ_COILS)
            {
                bit_array = md_coils;
                area_count = APP_MD_COIL_USED_COUNT;
            }
            else
            {
                bit_array = md_discrete_inputs;
                area_count = APP_MD_DISCRETE_USED_COUNT;
            }

            if (address >= area_count || quantity > (area_count - address))
            {
                exception = MD_EX_ILLEGAL_ADDRESS;
                break;
            }

            byte_count = (uint8_t)((quantity + 7U) / 8U);
            md_Content(MD_CONTENT_U8, &byte_count, 1U);//响应第一个字节为后续数据字节数
            md_Content(MD_CONTENT_BITS, &bit_array[address], quantity);//低地址状态从bit0开始打包
            reply_ready = 1U;
            break;

        case MD_FC_READ_HOLDING_REGISTERS://0x03读取保持寄存器
        case MD_FC_READ_INPUT_REGISTERS://0x04读取输入寄存器
            if (broadcast != 0U)//广播读请求保持静默且不执行
            {
                break;
            }

            address = md_request.read_address;
            quantity = md_request.read_quantity;

            if (md_request.data_len != 4U || quantity == 0U || quantity > 125U)
            {
                exception = MD_EX_ILLEGAL_VALUE;
                break;
            }

            if (md_request.function == MD_FC_READ_HOLDING_REGISTERS)
            {
                register_array = md_holding_registers;
                area_count = APP_MD_HOLDING_USED_COUNT;
            }
            else
            {
                register_array = md_input_registers;
                area_count = APP_MD_INPUT_USED_COUNT;
            }

            if (address >= area_count || quantity > (area_count - address))
            {
                exception = MD_EX_ILLEGAL_ADDRESS;
                break;
            }

            byte_count = (uint8_t)(quantity * 2U);
            md_Content(MD_CONTENT_U8, &byte_count, 1U);//响应第一个字节为后续数据字节数
            md_Content(MD_CONTENT_U16, &register_array[address], quantity);//每个寄存器高字节先发送
            reply_ready = 1U;
            break;

        case MD_FC_WRITE_SINGLE_COIL://0x05写单个线圈
            address = md_request.write_address;
            value = md_request.value;

            if (md_request.data_len != 4U || (value != 0xFF00U && value != 0x0000U))
            {
                exception = MD_EX_ILLEGAL_VALUE;
                break;
            }

            if (address >= APP_MD_COIL_USED_COUNT)
            {
                exception = MD_EX_ILLEGAL_ADDRESS;
                break;
            }

            coil_candidate[address] = value == 0xFF00U ? 1U : 0U;
            coil_changed = 1U;
            md_Content(MD_CONTENT_RAW, &md_jiexi[2], 4U);//0x05正常响应原样回显地址和值
            reply_ready = 1U;
            break;

        case MD_FC_WRITE_SINGLE_REGISTER://0x06写单个保持寄存器
            address = md_request.write_address;

            if (md_request.data_len != 4U)
            {
                exception = MD_EX_ILLEGAL_VALUE;
                break;
            }

            if (address >= APP_MD_HOLDING_USED_COUNT)
            {
                exception = MD_EX_ILLEGAL_ADDRESS;
                break;
            }

            holding_candidate[address] = md_request.value;
            holding_changed = 1U;
            md_Content(MD_CONTENT_RAW, &md_jiexi[2], 4U);//0x06正常响应原样回显地址和值
            reply_ready = 1U;
            break;

        case MD_FC_WRITE_MULTIPLE_COILS://0x0F写多个线圈
            address = md_request.write_address;
            quantity = md_request.write_quantity;

            if (quantity == 0U || quantity > 1968U || md_request.byte_count != (uint8_t)((quantity + 7U) / 8U) || md_request.data_len != md_request.byte_count || md_jiexi_len != (uint16_t)(9U + md_request.byte_count))
            {
                exception = MD_EX_ILLEGAL_VALUE;
                break;
            }

            if (address >= APP_MD_COIL_USED_COUNT || quantity > (APP_MD_COIL_USED_COUNT - address))
            {
                exception = MD_EX_ILLEGAL_ADDRESS;
                break;
            }

            for (i = 0U; i < quantity; i++)
            {
                coil_candidate[address + i] = (uint8_t)((md_request.data[i / 8U] >> (i % 8U)) & 0x01U);
            }

            coil_changed = 1U;
            md_Content(MD_CONTENT_RAW, &md_jiexi[2], 4U);//0x0F响应回显起始地址和写入数量
            reply_ready = 1U;
            break;

        case MD_FC_WRITE_MULTIPLE_REGISTERS://0x10写多个保持寄存器
            address = md_request.write_address;
            quantity = md_request.write_quantity;

            if (quantity == 0U || quantity > 123U || md_request.byte_count != (uint8_t)(quantity * 2U) || md_request.data_len != md_request.byte_count || md_jiexi_len != (uint16_t)(9U + md_request.byte_count))
            {
                exception = MD_EX_ILLEGAL_VALUE;
                break;
            }

            if (address >= APP_MD_HOLDING_USED_COUNT || quantity > (APP_MD_HOLDING_USED_COUNT - address))
            {
                exception = MD_EX_ILLEGAL_ADDRESS;
                break;
            }

            for (i = 0U; i < quantity; i++)
            {
                holding_candidate[address + i] = ((uint16_t)md_request.data[i * 2U] << 8U) | md_request.data[i * 2U + 1U];
            }

            holding_changed = 1U;
            md_Content(MD_CONTENT_RAW, &md_jiexi[2], 4U);//0x10响应回显起始地址和写入数量
            reply_ready = 1U;
            break;

        case MD_FC_REPORT_SLAVE_ID://0x11报告从机标识
            if (broadcast != 0U)//广播请求不回复
            {
                break;
            }

            if (md_request.data_len != 0U || md_jiexi_len != 4U)
            {
                exception = MD_EX_ILLEGAL_VALUE;
                break;
            }

            byte_count = 4U;
            md_Content(MD_CONTENT_U8, &byte_count, 1U);//后续包含4个标识字节
            md_Content(MD_CONTENT_U8, &md_address, 1U);//从机标识使用当前Modbus地址
            value = 0x00FFU;
            md_Content(MD_CONTENT_U8, &value, 1U);//0xFF表示从机正在运行
            value = APP_MD_VERSION_MAJOR;
            md_Content(MD_CONTENT_U8, &value, 1U);//附加主版本号
            value = APP_MD_VERSION_MINOR;
            md_Content(MD_CONTENT_U8, &value, 1U);//附加次版本号
            reply_ready = 1U;
            break;

        case MD_FC_READ_WRITE_MULTIPLE_REGISTERS://0x17先写多个保持寄存器再读取
            if (broadcast != 0U)//0x17包含读取操作，广播请求不执行
            {
                break;
            }

            read_address = md_request.read_address;
            read_quantity = md_request.read_quantity;
            address = md_request.write_address;
            quantity = md_request.write_quantity;

            if (read_quantity == 0U || read_quantity > 125U || quantity == 0U || quantity > 121U || md_request.byte_count != (uint8_t)(quantity * 2U) || md_request.data_len != md_request.byte_count || md_jiexi_len != (uint16_t)(13U + md_request.byte_count))
            {
                exception = MD_EX_ILLEGAL_VALUE;
                break;
            }

            if (read_address >= APP_MD_HOLDING_USED_COUNT || read_quantity > (APP_MD_HOLDING_USED_COUNT - read_address) || address >= APP_MD_HOLDING_USED_COUNT || quantity > (APP_MD_HOLDING_USED_COUNT - address))
            {
                exception = MD_EX_ILLEGAL_ADDRESS;
                break;
            }

            for (i = 0U; i < quantity; i++)
            {
                holding_candidate[address + i] = ((uint16_t)md_request.data[i * 2U] << 8U) | md_request.data[i * 2U + 1U];
            }

            holding_changed = 1U;
            byte_count = (uint8_t)(read_quantity * 2U);
            md_Content(MD_CONTENT_U8, &byte_count, 1U);//0x17响应第一个字节是读取数据字节数
            md_Content(MD_CONTENT_U16, &holding_candidate[read_address], read_quantity);//按照写入后的结果返回读取数据
            reply_ready = 1U;
            break;

        default:
            exception = MD_Exter();//标准功能码未处理时进入赛时新增功能码入口
            if (exception == APP_MD_EXTER_NOT_HANDLED) exception = MD_EX_ILLEGAL_FUNCTION;//新增入口仍未处理才返回异常01
            else if (exception == APP_MD_EXTER_OK) reply_ready = 1U;//新增功能码已经组装好正常响应内容
            break;
    }

    if (holding_changed != 0U && exception == 0U)//先验证全部业务参数，再原子提交保持寄存器
    {
        if (holding_candidate[APP_MD_HR_REPORT_CODE] < 1U || holding_candidate[APP_MD_HR_REPORT_CODE] > 3U || holding_candidate[APP_MD_HR_DAC_VALUE] > 4095U || holding_candidate[APP_MD_HR_ALARM_MODE] < 1U || holding_candidate[APP_MD_HR_ALARM_MODE] > 2U || holding_candidate[APP_MD_HR_DEVICE_ID] == 0U || holding_candidate[APP_MD_HR_DEVICE_ID] == 0xFFFFU || holding_candidate[APP_MD_HR_SLAVE_ADDRESS] == 0U || holding_candidate[APP_MD_HR_SLAVE_ADDRESS] > 247U || holding_candidate[APP_MD_HR_BAUD_CODE] > 2U || holding_candidate[APP_MD_HR_DATA_BITS] > 1U || holding_candidate[APP_MD_HR_STOP_BITS] < 1U || holding_candidate[APP_MD_HR_STOP_BITS] > 2U || holding_candidate[APP_MD_HR_PARITY] > 2U || (holding_candidate[APP_MD_HR_CHANNEL_ENABLE_MASK] & 0xFFC0U) != 0U || (holding_candidate[APP_MD_HR_ALARM_ENABLE_MASK] & 0xFFC0U) != 0U || holding_candidate[APP_MD_HR_ALARM_SCAN_MS] == 0U || (holding_candidate[APP_MD_HR_REPORT_DATA_MASK] & 0xFFC0U) != 0U)
        {
            exception = MD_EX_ILLEGAL_VALUE;//业务参数超出允许范围，整批写入均不生效
            reply_ready = 0U;
        }
        else
        {
            for (i = 0U; i < APP_MD_EXPOSED_CHANNEL_COUNT; i++)
            {
                ratio_address = app_md_hr_ratio_address[i];
                limit_address = app_md_hr_limit_address[i];
                if (md_holding_registers[ratio_address] != holding_candidate[ratio_address] ||
                    md_holding_registers[ratio_address + 1U] != holding_candidate[ratio_address + 1U] ||
                    md_holding_registers[limit_address] != holding_candidate[limit_address] ||
                    md_holding_registers[limit_address + 1U] != holding_candidate[limit_address + 1U])
                {
                    save_cf = 1U;//只有六路变比或阈值实际变化时才需要保存配置Flash
                    break;
                }
            }

            if (old_dac_value != holding_candidate[APP_MD_HR_DAC_VALUE])
            {
                save_cf = 1U;//DAC设定值变化时保存配置Flash
            }

            for (i = 0U; i < APP_MD_HOLDING_USED_COUNT; i++)
            {
                md_holding_registers[i] = holding_candidate[i];//全部验证成功后一次性提交
            }

            for (i = 0U; i < APP_MD_EXPOSED_CHANNEL_COUNT; i++)
            {
                channel_data_index = app_md_channel_data_index[i];
                ratio_address = app_md_hr_ratio_address[i];
                limit_address = app_md_hr_limit_address[i];
                if (APP_MD_WORD_ORDER == MD_WORD_AB_CD)
                {
                    value32 = ((uint32_t)holding_candidate[ratio_address] << 16U) | holding_candidate[ratio_address + 1U];
                }
                else
                {
                    value32 = ((uint32_t)holding_candidate[ratio_address + 1U] << 16U) | holding_candidate[ratio_address];
                }

                memcpy(&value_float, &value32, sizeof(value_float));
                md_data.ratio[channel_data_index] = value_float;

                if (APP_MD_WORD_ORDER == MD_WORD_AB_CD)
                {
                    value32 = ((uint32_t)holding_candidate[limit_address] << 16U) | holding_candidate[limit_address + 1U];
                }
                else
                {
                    value32 = ((uint32_t)holding_candidate[limit_address + 1U] << 16U) | holding_candidate[limit_address];
                }

                memcpy(&value_float, &value32, sizeof(value_float));
                md_data.limit[channel_data_index] = value_float;
            }

            md_data.report_code = holding_candidate[APP_MD_HR_REPORT_CODE];
            md_data.dac_value = holding_candidate[APP_MD_HR_DAC_VALUE];
            md_data.alarm_mode = holding_candidate[APP_MD_HR_ALARM_MODE];
            md_data.device_id = holding_candidate[APP_MD_HR_DEVICE_ID];
            md_data.slave_address = holding_candidate[APP_MD_HR_SLAVE_ADDRESS];
            md_data.baud_code = holding_candidate[APP_MD_HR_BAUD_CODE];
            md_data.data_bits = holding_candidate[APP_MD_HR_DATA_BITS];
            md_data.stop_bits = holding_candidate[APP_MD_HR_STOP_BITS];
            md_data.parity = holding_candidate[APP_MD_HR_PARITY];
            md_data.sleep_seconds = holding_candidate[APP_MD_HR_SLEEP_SECONDS];
            md_data.heartbeat_seconds = holding_candidate[APP_MD_HR_HEARTBEAT_SECONDS];
            md_data.channel_enable_mask = holding_candidate[APP_MD_HR_CHANNEL_ENABLE_MASK];
            md_data.alarm_enable_mask = holding_candidate[APP_MD_HR_ALARM_ENABLE_MASK];
            md_data.alarm_scan_ms = holding_candidate[APP_MD_HR_ALARM_SCAN_MS];
            md_data.report_data_mask = holding_candidate[APP_MD_HR_REPORT_DATA_MASK];

            if (APP_MD_WORD_ORDER == MD_WORD_AB_CD)
            {
                md_data.time = ((uint32_t)holding_candidate[APP_MD_HR_TIME] << 16U) | holding_candidate[APP_MD_HR_TIME + 1U];
            }
            else
            {
                md_data.time = ((uint32_t)holding_candidate[APP_MD_HR_TIME + 1U] << 16U) | holding_candidate[APP_MD_HR_TIME];
            }

            for (i = 0U; i < APP_MD_CHANNEL_COUNT; i++)
            {
                bw_channel_data.ratio[i] = md_data.ratio[i];//Modbus写入后同步对应通道变比给自定义报文
                bw_channel_data.limit[i] = md_data.limit[i];//Modbus写入后同步对应通道阈值给自定义报文
            }
            bw_report_code = (uint8_t)md_data.report_code;
            bw_alarm_mode = (uint8_t)md_data.alarm_mode;
            bw_device_id = md_data.device_id;
            bw_dac_value = md_data.dac_value;

            if (old_dac_value != md_data.dac_value)
            {
                DAC_PA4_SetValue(bw_dac_value);//写DAC寄存器后立即更新硬件输出
                save_cf = 1U;
            }

            if (old_device_id != md_data.device_id)
            {
                save_boot = 1U;
            }

            if (old_baud_code != md_data.baud_code)
            {
                if (md_data.baud_code == 0U) bw_pending_baudrate = 4800U;
                else if (md_data.baud_code == 1U) bw_pending_baudrate = 9600U;
                else bw_pending_baudrate = 19200U;
                save_boot = 1U;
                bw_baud_code = md_data.baud_code == 0U ? 0x11U : (md_data.baud_code == 1U ? 0x12U : 0x13U);
            }

            if (old_data_bits != md_data.data_bits || old_stop_bits != md_data.stop_bits || old_parity != md_data.parity)
            {
                bw_data_bits = (uint8_t)md_data.data_bits;
                bw_stop_bits = (uint8_t)md_data.stop_bits;
                bw_parity = (uint8_t)md_data.parity;
                save_cf = 1U;
            }

            if (old_slave_address != md_data.slave_address)
            {
                pending_slave_address = md_data.slave_address;//响应仍使用请求中的旧地址
            }

            if (old_time_word0 != holding_candidate[APP_MD_HR_TIME] || old_time_word1 != holding_candidate[APP_MD_HR_TIME + 1U])
            {
                bw_set_time(md_data.time);//写时间寄存器后同步RTC
            }

            if (save_cf != 0U)
            {
                BW_Config_Save();
            }

            if (save_boot != 0U)
            {
                if (Boot_ParamLoad(&boot_param) == false) Boot_ParamSetDefault(&boot_param);
                boot_param.device_id = bw_device_id;
                if (md_data.baud_code == 0U) boot_param.baudrate = 4800U;
                else if (md_data.baud_code == 1U) boot_param.baudrate = 9600U;
                else boot_param.baudrate = 19200U;
                if (Boot_ParamSave(&boot_param) == false)
                {
                    exception = MD_EX_DEVICE_FAILURE;
                    reply_ready = 0U;
                }
            }

            if (exception == 0U) MD_Write_Exter();//标准保持寄存器写入成功后执行赛时新增业务
        }
    }

    if (coil_changed != 0U && exception == 0U)//全部验证完成后原子提交线圈并执行对应业务
    {
        for (i = 0U; i < APP_MD_COIL_USED_COUNT; i++)
        {
            md_coils[i] = coil_candidate[i];
        }

        md_data.auto_report = md_coils[APP_MD_COIL_AUTO_REPORT_ENABLE];
        md_data.heartbeat = md_coils[APP_MD_COIL_HEARTBEAT_ENABLE];
        md_data.alarm_enable = md_coils[APP_MD_COIL_ALARM_ENABLE];
        md_data.sampling_enable = md_coils[APP_MD_COIL_SAMPLING_ENABLE];
        md_data.dac_enable = md_coils[APP_MD_COIL_DAC_ENABLE];
        bw_auto_report = md_data.auto_report;

        for (i = 0U; i < APP_MD_CHANNEL_COUNT; i++)
        {
            if (md_coils[app_md_coil_clear_alarm_address[i]] != 0U)
            {
                md_data.alarm[i] = 0U;
                bw_channel_data.alarm[i] = 0U;//同步清除自定义报文中的同通道报警状态
                md_coils[app_md_coil_clear_alarm_address[i]] = 0U;//动作型线圈执行后自动复位
            }
        }

        if (md_coils[APP_MD_COIL_CLEAR_ALL_ALARMS] != 0U)
        {
            memset(md_data.alarm, 0, sizeof(md_data.alarm));
            memset(bw_channel_data.alarm, 0, sizeof(bw_channel_data.alarm));//同步清除自定义报文中的六路报警状态
            md_coils[APP_MD_COIL_CLEAR_ALL_ALARMS] = 0U;
        }

        if (md_coils[APP_MD_COIL_CLEAR_ALARM_LOG] != 0U)
        {
            bw_alarm_index = 0U;
            bw_alarm_total = 0U;
            memset(md_data.alarm_record, 0, sizeof(md_data.alarm_record));
            spi_flash_sector_erase(0x4000U);//清除当前工程的报警记录Flash区
            BW_Alarm_SaveHead();
            BW_Alarm_Refresh();
            md_coils[APP_MD_COIL_CLEAR_ALARM_LOG] = 0U;
        }

        if (md_coils[APP_MD_COIL_REBOOT] != 0U)
        {
            bw_reboot_pending = 1U;//由BW_Task在响应发送完毕后执行复位
            md_coils[APP_MD_COIL_REBOOT] = 0U;
        }

        if (md_coils[APP_MD_COIL_FACTORY_RESET] != 0U)
        {
            for (i = 0U; i < APP_MD_CHANNEL_COUNT; i++)
            {
                bw_channel_data.ratio[i] = 1.0f;//恢复对应通道默认变比
                bw_channel_data.limit[i] = 100.0f;//恢复对应通道默认报警阈值
                bw_channel_data.alarm[i] = 0U;//清除对应通道报警状态
            }
            bw_dac_value = 0U;
            bw_report_code = 1U;
            bw_alarm_mode = 2U;
            bw_auto_report = 0U;
            bw_alarm_index = 0U;
            bw_alarm_total = 0U;
            DAC_PA4_SetValue(0U);
            BW_Config_Save();
            spi_flash_sector_erase(0x4000U);
            BW_Alarm_SaveHead();
            Boot_ParamSetDefault(&boot_param);
            if (Boot_ParamSave(&boot_param) == false)
            {
                exception = MD_EX_DEVICE_FAILURE;
                reply_ready = 0U;
            }
            else
            {
                pending_slave_address = 1U;
                bw_reboot_pending = 1U;
            }
            md_coils[APP_MD_COIL_FACTORY_RESET] = 0U;
        }

        if (md_coils[APP_MD_COIL_UPDATE_REQUEST] != 0U)
        {
            bw_update_pending = 1U;//由BW_Task保存升级请求并进入Bootloader
            md_coils[APP_MD_COIL_UPDATE_REQUEST] = 0U;
        }

        if (md_coils[APP_MD_COIL_SLEEP_REQUEST] != 0U)
        {
            bw_sleep_pending = 1U;//由BW_Task在响应发送完毕后进入休眠
            md_coils[APP_MD_COIL_SLEEP_REQUEST] = 0U;
        }

        if (md_coils[APP_MD_COIL_SAVE_CONFIG] != 0U)
        {
            BW_Config_Save();
            BW_Alarm_SaveHead();
            if (Boot_ParamLoad(&boot_param) == false) Boot_ParamSetDefault(&boot_param);
            boot_param.device_id = bw_device_id;
            boot_param.baudrate = bw_get_baudrate();
            if (Boot_ParamSave(&boot_param) == false)
            {
                exception = MD_EX_DEVICE_FAILURE;
                reply_ready = 0U;
            }
            md_coils[APP_MD_COIL_SAVE_CONFIG] = 0U;
        }

        if (md_data.dac_enable == 0U) DAC_PA4_SetValue(0U);
        else DAC_PA4_SetValue(bw_dac_value);
        md_coils[APP_MD_COIL_REPORT_ONCE] = 0U;//预留动作执行后复位，具体上报格式按现场题目补充
        md_coils[APP_MD_COIL_IDENTIFY_DEVICE] = 0U;//预留寻找设备动作执行后复位
        if (exception == 0U) MD_Write_Exter();//标准线圈写入成功后执行赛时新增业务
    }

    if (broadcast == 0U)//广播请求无论成功还是失败都必须保持静默
    {
        if (exception != 0U)
        {
            MD_Exception(md_request.function, exception);//发送标准异常响应
        }
        else if (reply_ready != 0U)
        {
            md_Reply(md_request.function, md_content, md_content_len);//组装正常RTU响应
            md_reply_back();//通过RS485发送二进制响应
        }
    }

    if (exception == 0U && pending_slave_address != 0U)
    {
        md_address = (uint8_t)pending_slave_address;//必须在旧地址响应发送完毕后切换从机地址
    }

    if (exception == 0U && (old_baud_code != md_data.baud_code || old_data_bits != md_data.data_bits || old_stop_bits != md_data.stop_bits || old_parity != md_data.parity))
    {
        bw_baud_pending = 1U;//由BW_Task在本次响应发送完成后切换串口波特率
    }

    return 1U;//本次数据属于Modbus，不能再交给初赛自定义报文处理
}


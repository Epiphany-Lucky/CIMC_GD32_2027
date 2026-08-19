#include "APP_TF.h"
#include "APP_Task.h"
#include "USART.h"
#include "gd32f4xx.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

extern void rtc_get_time(rtc_parameter_struct *rtc_time);

//宏定义

#define APP_TF_INIT_OK_TEXT       "TF OK\r\n"
#define APP_TF_INIT_ERROR_TEXT    "TF ERROR:%s\r\n"
#define APP_TF_FIXED_FOLDER       "0:/DATA"
#define APP_TF_FIXED_FILE         "DATA.TXT"
#define APP_TF_FILE_PREFIX        "DATA"
#define APP_TF_FILE_EXTENSION     ".TXT"

// 规则1固定名称，规则2日期，规则3日期时间，规则4序号，规则5设备ID。
// 规则6、7、8是三个赛时自定义位置，只需修改文件底部对应的 case。

//数组字符串 变量名定义

uint8_t TF_Store[APP_TF_STORE_SIZE];
uint16_t TF_StoreLength;

float TF_Read_Value[APP_TF_READ_MAX_RECORDS];//读取的数值放在这里
char TF_Read_String[APP_TF_READ_MAX_RECORDS][APP_TF_READ_STRING_SIZE];//读取后TF_Read_String[0] = "01 03 00 00 00 02 C4 0B";
uint16_t TF_Read_ValueCount;//读取数值条数
uint16_t TF_Read_StringCount;//读取字符串条数
uint16_t TF_Read_RecordCount;

/* TF卡是否已经初始化成功：0未就绪，1已就绪。 */
static uint8_t APP_TF_Ready;

/* 是否允许周期写入：0停止记录，1正在记录。 */
static uint8_t APP_TF_Recording;


APP_TF_NameContext_t APP_TF_NameContext;

static uint8_t APP_TF_MakeFileName(uint8_t rule,
                                   uint32_t sequence,
                                   char *output,
                                   uint16_t output_size);
static uint8_t APP_TF_MakeFolderName(uint8_t rule,
                                     uint32_t sequence,
                                     char *output,
                                     uint16_t output_size);

//输出字符串生成 负责把“下一条准备写入的数据”组装到内存中的TF_Store。

// 清空原内容，然后按照 printf 格式生成本次准备写入的一条数据。
uint8_t APP_TF_StoreMake(const char *format, ...)
{
    va_list arguments;
    int written;

    TF_StoreLength = 0U;
    TF_Store[0] = '\0';
    if(format == NULL) {
        return 0U;
    }
    va_start(arguments, format);
    written = vsnprintf((char *)TF_Store, sizeof(TF_Store), format, arguments);
    va_end(arguments);
    if((written < 0) || ((uint32_t)written >= sizeof(TF_Store))) {
        TF_Store[0] = '\0';
        return 0U;
    }
    TF_StoreLength = (uint16_t)written;
    return 1U;
}

// 保留原内容，并按照 printf 格式继续向 TF_Store 末尾拼接数据。
uint8_t APP_TF_StoreAppend(const char *format, ...)
{
    va_list arguments;
    int written;

    if((format == NULL) || (TF_StoreLength >= sizeof(TF_Store))) {
        return 0U;
    }
    va_start(arguments, format);
    written = vsnprintf((char *)&TF_Store[TF_StoreLength],
                        sizeof(TF_Store) - TF_StoreLength,
                        format, arguments);
    va_end(arguments);
    if((written < 0) ||
       ((uint32_t)written >= (sizeof(TF_Store) - TF_StoreLength))) {
        return 0U;
    }
    TF_StoreLength = (uint16_t)(TF_StoreLength + written);
    return 1U;
}

// 把二进制报文转换成十六进制文本，例如01 03 00 00，每次仍然只写一行。
/*例如
uint8_t modbus_frame[] = {
    0x01, 0x03, 0x00, 0x00,
    0x00, 0x02, 0xC4, 0x0B
};

APP_TF_StoreHex(modbus_frame,
                sizeof(modbus_frame),
                " ");
*/
uint8_t APP_TF_StoreHex(const uint8_t *data,
                        uint16_t length,
                        const char *separator)
{
    uint16_t index;

    TF_StoreLength = 0U;
    TF_Store[0] = '\0';
    if((data == NULL) || (length == 0U)) {
        return 0U;
    }
    if(separator == NULL) {
        separator = "";
    }
    for(index = 0U; index < length; index++) {
        if((index != 0U) &&
           (APP_TF_StoreAppend("%s", separator) == 0U)) {
            TF_StoreLength = 0U;
            return 0U;
        }
        if(APP_TF_StoreAppend("%02X", data[index]) == 0U) {
            TF_StoreLength = 0U;
            return 0U;
        }
    }
    return 1U;
}


//创建文件0:/config.ini   0:/log.txt

static APP_TF_Result_t APP_TF_CreateDefaultFiles(void)
{
    static const char default_config[] =
        "[info]\r\n"
        "dID=1\r\n"
        "[ratio]\r\n"
        "CH0=1.000\r\n"
        "CH1=1.000\r\n"
        "CH2=1.000\r\n"
        "[limit]\r\n"
        "CH0=3.300\r\n"
        "CH1=3.300\r\n"
        "CH2=3.300\r\n";//0:/Config.ini

    static const char empty_log[] = "";// 0:/log.txt

    /*
     * config.ini 不存在时才写入默认配置。
     * sizeof(default_config) - 1U 用于去掉字符串末尾的 '\0'。
     */
    if (TF_FileExists("0:/Config.ini") == 0U)
    {
        if (TF_FileWriteAll("0:/Config.ini",
                            default_config,
                            (uint16_t)(sizeof(default_config) - 1U)) == 0U)
        {
            return TF_GetLastError();
        }
    }

    /*
     * log.txt 不存在时创建空文件。
     * 传入长度0，只创建文件，不写入正文。
     */
    if (TF_FileExists("0:/log.txt") == 0U)
    {
        if (TF_FileWriteAll("0:/log.txt",
                            empty_log,
                            0U) == 0U)
        {
            return TF_GetLastError();
        }
    }

    return APP_TF_OK;
}


//读取原始配置文本

#define APP_TF_CONFIG_BUFFER_SIZE 512U  //最多使用 512 字节内存保存配置文件

static char APP_TF_ConfigBuffer[APP_TF_CONFIG_BUFFER_SIZE]; //用于保存从 TF 卡读取的文件内容
static uint16_t APP_TF_ConfigLength;//用于记录实际从文件中读取了多少个字节

static APP_TF_Result_t APP_TF_ReadConfigFile(void)
{
    uint8_t status;

    APP_TF_ConfigLength = 0U;
    memset(APP_TF_ConfigBuffer, 0, sizeof(APP_TF_ConfigBuffer));//把 APP_TF_ConfigBuffer 数组中的所有字节全部清零

   /* 读取最多 sizeof - 1 个字节， 保留最后一个位置用于添加字符串结束符 '\0'   */
    status = TF_FileReadAll("0:/Config.ini",
                            APP_TF_ConfigBuffer,
                            sizeof(APP_TF_ConfigBuffer) - 1U,
                            &APP_TF_ConfigLength);

    if (status == 0U)
    {
        return TF_GetLastError();
    }
  
     /* TF_FileReadAll()不会自动添加字符串结束符，所以必须手动添加  */     
    APP_TF_ConfigBuffer[APP_TF_ConfigLength] = '\0';

    return APP_TF_OK;
}


//实时读取变比和阈值到TF卡中

APP_TF_Result_t APP_TF_SaveConfig(void)
{
    static char config_text[512];
    int length;

    /*
     * TF卡还没有初始化，或者拔卡后已经停止使用，
     * 此时不执行写卡。
     */
    if (APP_TF_Ready == 0U)
    {
        return APP_TF_ERROR_NOT_READY;
    }

    /*
     * 从系统当前运行变量读取三路变比和阈值，
     * 生成完整config.ini文本。
     */
    length = snprintf(
        config_text,
        sizeof(config_text),

        "[info]\r\n"
        "dID=%u\r\n"
        "[ratio]\r\n"
        "CH0=%.3f\r\n"
        "CH1=%.3f\r\n"
        "CH2=%.3f\r\n"
        "[limit]\r\n"
        "CH0=%.3f\r\n"
        "CH1=%.3f\r\n"
        "CH2=%.3f\r\n",

        (unsigned int)bw_device_id,
        bw_channel_data.ratio[BW_CHANNEL_SAMPLE_VOLTAGE1],
        bw_channel_data.ratio[BW_CHANNEL_SAMPLE_VOLTAGE2],
        bw_channel_data.ratio[BW_CHANNEL_CURRENT],
        bw_channel_data.limit[BW_CHANNEL_SAMPLE_VOLTAGE1],
        bw_channel_data.limit[BW_CHANNEL_SAMPLE_VOLTAGE2],
        bw_channel_data.limit[BW_CHANNEL_CURRENT]);

    /*
     * 检查格式化失败或缓冲区不足。
     */
    if (length < 0 ||
        (uint32_t)length >= sizeof(config_text))
    {
        return APP_TF_ERROR_OVERFLOW;
    }

    /*
     * 覆盖写入完整config.ini。
     */
    if (TF_FileWriteAll("0:/Config.ini",
                        config_text,
                        (uint16_t)length) == 0U)
    {
        /*
         * 写卡失败通常表示TF卡被拔出。
         * 清零后可阻止周期任务继续反复访问。
         */
        APP_TF_Ready = 0U;
        APP_TF_Recording = 0U;

        return TF_GetLastError();
    }

    return APP_TF_OK;
}





//TF_Init_Result

// 这里只处理题目要求的485串口提示，赛时若提示文字改变只改这里。
static void TF_Init_Result(APP_TF_Result_t result)
{
    if(result == APP_TF_OK) 
		{
      RS485_Printf(APP_TF_INIT_OK_TEXT);
    } else 
		{
        RS485_Printf(APP_TF_INIT_ERROR_TEXT, TF_ErrorText(result));
    }
}

//TF初始化

// 初始化SDIO并挂载FatFs；成功后顺便读取TF卡中保存的设备ID。
APP_TF_Result_t APP_TF_Init(void)
{
    APP_TF_Result_t result; // 用来保存TF卡函数的执行结果
    uint16_t device_id;
	
/* 初始化开始前，先清除原来的工作状态。 */
    APP_TF_Ready = 0U;
    APP_TF_Recording = 0U;
	
    if(TF_ManagedInit() == 0U)
			{
        result = TF_GetLastError();
        if(result == APP_TF_OK)
				{
            result = APP_TF_ERROR_STORAGE;
        }

        TF_Init_Result(result);
        return result;
      }
		
    /* 挂载成功后立即创建题目要求的两个一级目录
    result = TF_CreateDirectory("0:/sample");
    if(result != APP_TF_OK) 
		{
        TF_Init_Result(result);
        return result;
    }
    result = TF_CreateDirectory("0:/log");
    if(result != APP_TF_OK) 
		{
        TF_Init_Result(result);
        return result;
    }
*/		
			
			
			/*
     * TF卡已经完成初始化和挂载，
     * 在这里创建 config.ini 和 log.txt。
     */
    result = APP_TF_CreateDefaultFiles();

    if (result != APP_TF_OK)
    {
        TF_Init_Result(result);
        return result;
    }
	

		
    device_id = ID_Read_SD();
    if(device_id != TF_ID_INVALID) // 如果从TF卡中读取到的设备ID有效，就保存到文件命名上下文中
			{
        APP_TF_NameContext.device_id = device_id;
      }
			
APP_TF_Ready = 1U;
/* 当前工程没有开始记录命令，因此初始化成功后自动开始记录。 */
APP_TF_Recording = 1U;
	
			
			
//实时保存变比阈值到TF卡中，上电后把SPI Flash恢复的当前参数同步到config.ini
result = APP_TF_SaveConfig();

if (result != APP_TF_OK)
{
    TF_Init_Result(result);
    return result;
}


/* 再读取config.ini 
result = APP_TF_ReadConfigFile();

if (result != APP_TF_OK)
{
    RS485_Printf("config read error:%s\r\n", 
                 TF_ErrorText(result));

    return result;
}

RS485_Printf("config length:%u\r\n",
             APP_TF_ConfigLength);

RS485_Printf("config content:\r\n%s\r\n",
             APP_TF_ConfigBuffer);

*/
			
    TF_Init_Result(APP_TF_OK);
    return APP_TF_OK;
}

//TF读取

// folder_name_rule和file_name_rule直接传1～8；模式0读前n条，模式1读后n条。
APP_TF_Result_t APP_TF_Read(uint8_t folder_name_rule,
                            uint8_t file_name_rule,
                            APP_TF_ReadMode_t mode,
                            uint16_t record_count)//返回值APP_TF_Result_t
{
    rtc_parameter_struct rtc;//定义一个局部变量rtc，用于临时接收GD32 RTC当前时间

    if((folder_name_rule < APP_TF_NAME_1_FIXED) ||
       (folder_name_rule > APP_TF_NAME_8_CUSTOM3) ||
       (file_name_rule < APP_TF_NAME_1_FIXED) ||
       (file_name_rule > APP_TF_NAME_8_CUSTOM3) ||
       (mode > TF_READ_LAST)) {
        return APP_TF_ERROR_PARAM;
    }
    rtc_get_time(&rtc);
    APP_TF_NameContext.time.year = (uint16_t)(2000U + rtc.year);
    APP_TF_NameContext.time.month = rtc.month;
    APP_TF_NameContext.time.day = rtc.date;
    APP_TF_NameContext.time.hour = rtc.hour;
    APP_TF_NameContext.time.minute = rtc.minute;
    APP_TF_NameContext.time.second = rtc.second;

    return TF_ManagedRead(folder_name_rule, file_name_rule, (uint8_t)mode,
                          record_count,
                          APP_TF_MakeFolderName, APP_TF_MakeFileName,
                          TF_Read_Value, APP_TF_READ_MAX_RECORDS,
                          &TF_Read_ValueCount,
                          &TF_Read_String[0][0], APP_TF_READ_STRING_SIZE,
                          APP_TF_READ_MAX_RECORDS, &TF_Read_StringCount,
                          &TF_Read_RecordCount);//真正的读取工作全部交给TF_ManagedRead()
}

//TF写入

// 两个命名规则都直接传1～8；底层会自动建目录、建文件、追加和达到上限后切换。
//
APP_TF_Result_t APP_TF_Write(uint8_t folder_name_rule,//文件夹命名规则
                             uint16_t max_folders,//0表示不限制文件夹数量。
                             uint16_t max_files_per_folder,//每个文件夹中最多允许存在多少个文件。
                             uint8_t file_name_rule,//文件命名规则
                             uint32_t max_records_per_file,//每个文件最多允许保存多少条记录。
                             APP_TF_WriteMode_t mode,//模式0：正常追加 模式1：按键修改 模式2覆盖文件
                             const char *section,//表示分组名 没有分组限制section = NULL
                             const char *header)//可选表头，不需要表头时传NULL
{
    rtc_parameter_struct rtc;

    if((folder_name_rule < APP_TF_NAME_1_FIXED) ||
       (folder_name_rule > APP_TF_NAME_8_CUSTOM3) ||
       (file_name_rule < APP_TF_NAME_1_FIXED) ||
       (file_name_rule > APP_TF_NAME_8_CUSTOM3) ||
       (mode > TF_WRITE_OVERWRITE) || (TF_StoreLength == 0U)) {
        return APP_TF_ERROR_PARAM;
    }
    rtc_get_time(&rtc);
    APP_TF_NameContext.time.year = (uint16_t)(2000U + rtc.year);
    APP_TF_NameContext.time.month = rtc.month;
    APP_TF_NameContext.time.day = rtc.date;
    APP_TF_NameContext.time.hour = rtc.hour;
    APP_TF_NameContext.time.minute = rtc.minute;
    APP_TF_NameContext.time.second = rtc.second;

    return TF_ManagedWrite(folder_name_rule, max_folders,
                           max_files_per_folder, file_name_rule,
                           max_records_per_file, (uint8_t)mode, section,
                           &APP_TF_NameContext.time,
                           TF_Store, TF_StoreLength,
                           header, /* 将应用层指定的可选表头传给底层 */
                           APP_TF_MakeFolderName, APP_TF_MakeFileName);
}

//文件命名格式

// 规则1～5已写好；赛时出现特殊格式时，优先修改规则6、7、8中的一个。
static uint8_t APP_TF_MakeFileName(uint8_t rule,
                                   uint32_t sequence,
                                   char *output,
                                   uint16_t output_size)
{
    int length = -1;
    TF_Time_t *time = &APP_TF_NameContext.time;

    switch(rule) {
    case APP_TF_NAME_1_FIXED:
        length = snprintf(output, output_size, "%s", APP_TF_FIXED_FILE);
        break;
    case APP_TF_NAME_2_DATE:
        length = snprintf(output, output_size, "%s%04u%02u%02u%s",
                          APP_TF_FILE_PREFIX, time->year, time->month,
                          time->day, APP_TF_FILE_EXTENSION);//DATA + 2026 + 08 + 12 + .TXT
        break;
    case APP_TF_NAME_3_DATETIME:
        length = snprintf(output, output_size,
                          "%s%04u%02u%02u%02u%02u%02u%s",
                          APP_TF_FILE_PREFIX, time->year, time->month,
                          time->day, time->hour, time->minute, time->second,
                          APP_TF_FILE_EXTENSION);//DATA + 2026 + 08 + 12 + 09 + 05 + 07 + .TXT
        break;
    case APP_TF_NAME_4_SEQUENCE:
        length = snprintf(output, output_size, "%s%04lu%s",
                          APP_TF_FILE_PREFIX, (unsigned long)sequence,
                          APP_TF_FILE_EXTENSION);//DATA（sequence）.TXT，sequence为0000的四位数
        break;
    case APP_TF_NAME_5_DEVICE_ID:
        length = snprintf(output, output_size, "ID%u%s",
                          APP_TF_NameContext.device_id,
                          APP_TF_FILE_EXTENSION);//ID（device_id）.TXT
        break;
    case APP_TF_NAME_6_CUSTOM1:
        length = snprintf(output, output_size, "sampleA%04lu.txt",
                          (unsigned long)sequence);//sampleA(sequence).txt
        break;
    case APP_TF_NAME_7_CUSTOM2:
        length = snprintf(output, output_size,
                          "ID%u_CH%u_%04u%02u%02u.txt",
                          APP_TF_NameContext.device_id,
                          APP_TF_NameContext.channel,
                          time->year, time->month, time->day);//ID1001_CH2_20260812.txt
        break;
    case APP_TF_NAME_8_CUSTOM3:
        length = snprintf(output, output_size, "log%u.txt",
                          APP_TF_NameContext.boot_count);//log6.txt
        break;
    default:
        break;
    }
    return (uint8_t)((length >= 0) && ((uint32_t)length < output_size));
}

//文件夹命名格式

// 文件夹和文件使用同样的1～8号规则，但这里生成的是完整文件夹路径。
static uint8_t APP_TF_MakeFolderName(uint8_t rule,  
                                     uint32_t sequence,
                                     char *output,
                                     uint16_t output_size)
{
    int length = -1;//length用于保存snprintf()生成了多少个字符。
    TF_Time_t *time = &APP_TF_NameContext.time;

    switch(rule) {
    case APP_TF_NAME_1_FIXED://规则1：固定文件夹名称0:/DATA
        length = snprintf(output, output_size, "%s", APP_TF_FIXED_FOLDER);
        break;
    case APP_TF_NAME_2_DATE:
        length = snprintf(output, output_size, "0:/%04u%02u%02u",
                          time->year, time->month, time->day);//规则2：日期命名0:/20260812
        break;
    case APP_TF_NAME_3_DATETIME:
        length = snprintf(output, output_size,
                          "0:/%04u_%02u_%02u_%02u_%02u_%02u",
                          time->year, time->month, time->day,
		                      time->hour, time->minute, time->second);//规则3：日期和时间命名0:/2026_08_12_09_05_07
        break;
    case APP_TF_NAME_4_SEQUENCE://规则4：序号命名0:/DATA03
        length = snprintf(output, output_size, "0:/DATA%02lu",
                          (unsigned long)sequence);//%lu：输出unsigned long类型整数；02：至少显示2位，不足时前面补0
        
				break;
    case APP_TF_NAME_5_DEVICE_ID://规则5：设备ID命名0:/ID1001
        length = snprintf(output, output_size, "0:/ID%u",
                          APP_TF_NameContext.device_id);
        break;
    case APP_TF_NAME_6_CUSTOM1://ID + 设备ID + 下划线 + 年月日0:/ID1001_20260812
        length = snprintf(output, output_size, "0:/ID%u_%04u%02u%02u",
                          APP_TF_NameContext.device_id,
                          time->year, time->month, time->day);
        break;
    case APP_TF_NAME_7_CUSTOM2://CH + 通道号 + 下划线 + 文件夹序号0:/CH2_03
        length = snprintf(output, output_size, "0:/CH%u_%02lu",
                          APP_TF_NameContext.channel,
                          (unsigned long)sequence);
        break;
    case APP_TF_NAME_8_CUSTOM3://日期 + 下划线 + 序号0:/20260812_03
        length = snprintf(output, output_size,
                          "0:/%04u%02u%02u_%02lu",
                          time->year, time->month, time->day,
                          (unsigned long)sequence);
        break;
    default:
        break;
    }
    return (uint8_t)((length >= 0) && ((uint32_t)length < output_size));
}



/*
 * 保存三通道数据，每个新建或自动切换的数据文件都会先写入表头
记得改APP_TF.h
 */
APP_TF_Result_t TF_Save3(float ch0, float ch1, float ch2)
{
    /* 将三个浮点数转换成一行可直接写入TF卡的数据。 */
	 /*uint32_t time;
	  time = get_system_ms();*/
    if(APP_TF_StoreMake("%.3f|%.3f|%.3f",ch0, ch1, ch2) == 0U) 
		{
        return APP_TF_ERROR_OVERFLOW;
    }

    /*
     * 每个文件最多保存10条实际数据，表头不计入这10条记录。
     * 文件写满后，底层会自动切换到下一个文件并再次写入表头。
     */
    return APP_TF_Write(APP_TF_NAME_1_FIXED,
                        1U,
                        0U,
                        APP_TF_NAME_3_DATETIME,
                        10U,
                        TF_WRITE_APPEND,
                        NULL,
                        "ch0|ch1|ch2");
}


//周期记录任务
void APP_TF_RecordTask(void)
{
    static uint32_t last_write_ms = 0U;//上一次写入 TF 卡时的系统毫秒时间
    uint32_t now_ms;//本次进入函数时的当前系统毫秒时间
    APP_TF_Result_t result;

	 if (APP_TF_Ready == 0U || APP_TF_Recording == 0U)
    {
        return;
    }
	
    now_ms = get_system_ms();

    /* 每隔1秒写入一条三通道数据。 */
    if ((uint32_t)(now_ms - last_write_ms) < 1000UL)
    {
        return;
    }
		
    last_write_ms = now_ms;
    /*
     * 调用封装函数保存三通道数据。
     * ch0为电流，ch1为第一路电压，ch2为第二路电压。
     */
    result = TF_Save3(bw_channel_data.channel[BW_CHANNEL_SAMPLE_VOLTAGE1],
                      bw_channel_data.channel[BW_CHANNEL_SAMPLE_VOLTAGE2],
                      bw_channel_data.channel[BW_CHANNEL_CURRENT]);

			
    if (result != APP_TF_OK)
    {
      RS485_Printf("TF write error:%s\r\n",TF_ErrorText(result));
			APP_TF_Ready = 0;
			APP_TF_Recording = 0;
    }
}


//TF_Task 用户具体代码
void APP_TF_Task(void)
{
	
	
}

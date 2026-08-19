#ifndef __MODBUS_H
#define __MODBUS_H

#include "HeaderFiles.h"
#define MD_JIEXI_SIZE  256U//解析数组大小
#define MD_REPLY_SIZE  256U//上报数组大小

typedef struct
{
    uint8_t address;//请求中的从机地址
    uint8_t function;//功能码
    uint16_t read_address;//读取起始地址
    uint16_t read_quantity;//读取数量
    uint16_t write_address;//写入起始地址
    uint16_t write_quantity;//写入数量
    uint16_t value;//0x05或0x06的单个写入值
    uint8_t byte_count;//批量写入的数据字节数
    const uint8_t *data;//批量写入或未知功能码的数据区
    uint16_t data_len;//data指向的数据区实际长度
} MD_Request_t;//Modbus请求解析结果

//串口数组解析到modbsu
extern uint8_t md_jiexi[MD_JIEXI_SIZE];
extern uint16_t md_jiexi_len;
extern MD_Request_t md_request;//当前已经解析完成的Modbus请求
uint8_t md_jie_xi(void);//识别并保存二进制或十六进制文本形式的Modbus RTU请求
uint8_t md_is_rtu_candidate(void);//判断当前串口数据是否像Modbus RTU，用于错误CRC和非本站请求静默丢弃

//上报报文组装
extern uint8_t md_address;//从机地址
extern uint8_t md_reply[MD_REPLY_SIZE];//回复内容
extern uint16_t md_reply_len;//回复内容长度
uint16_t md_crc(const uint8_t *data, uint16_t length); //计算CRC-16/MODBUS校验值
void md_Reply(uint8_t function, const uint8_t *content, uint16_t content_len); //根据功能码和内容组装完整回复报文
void md_reply_back(void); //通过RS485发送md_reply中的二进制报文

//上报的内容部分组装
#define MD_CONTENT_SIZE 252U //Modbus回复内容区最大长度
#define MD_CONTENT_RAW 0U //直接追加原始字节
#define MD_CONTENT_U8 1U //追加8位无符号整数
#define MD_CONTENT_U16 2U //追加16位整数，高字节在前
#define MD_CONTENT_U32 3U //追加32位无符号整数
#define MD_CONTENT_S32 4U //追加32位有符号整数
#define MD_CONTENT_FLOAT 5U //追加32位浮点数
#define MD_CONTENT_BITS 6U //把多个0或1状态按位打包
extern uint8_t md_content[MD_CONTENT_SIZE]; //存储Modbus回复的内容部分
extern uint16_t md_content_len; //Modbus回复内容的实际长度

void md_content_start(void); //开始组装新内容并将md_content_len清零
void md_Content(uint8_t type, const void *data, uint16_t count); //编码数据并追加到md_content

//定义四类数据区
//数据区数组的大小
#define MD_COIL_COUNT 256U //线圈数量，地址范围0～255
#define MD_DISCRETE_COUNT 256U //离散输入数量，地址范围0～255
#define MD_HOLDING_COUNT 256U //保持寄存器数量，地址范围0～255
#define MD_INPUT_COUNT 256U //输入寄存器数量，地址范围0～255
//这几个宏本身不存储任何数据，它们只是四个数组的“编号”，用于告诉通用函数要操作哪一个数组。
#define MD_AREA_INPUT 0U //输入寄存器区，保存主站只读的16位数据
#define MD_AREA_HOLDING 1U //保持寄存器区，保存主站可读写的16位数据
#define MD_AREA_COIL 2U //线圈区，保存主站可读写的0或1状态
#define MD_AREA_DISCRETE 3U //离散输入区，保存主站只读的0或1状态
//转换的类型的宏定义
#define MD_EXCHANGE_U8 0U //把uint8_t数据转换后写入寄存器
#define MD_EXCHANGE_U16 1U //把uint16_t数据转换后写入寄存器
#define MD_EXCHANGE_U32 2U //把uint32_t数据拆成两个连续寄存器
#define MD_EXCHANGE_S32 3U //把int32_t数据拆成两个连续寄存器
#define MD_EXCHANGE_FLOAT 4U //把float数据拆成两个连续寄存器
#define MD_EXCHANGE_BITS 5U //把多个0或1写入线圈区或离散输入区
//数据保存格式
#define MD_WORD_AB_CD 0U //32位数据高16位存入低地址寄存器，低16位存入高地址寄存器
#define MD_WORD_CD_AB 1U //32位数据低16位存入低地址寄存器，高16位存入高地址寄存器
//数据区数组的外部声明
extern uint8_t md_coils[MD_COIL_COUNT]; //线圈数据区，每项只能保存0或1
extern uint8_t md_discrete_inputs[MD_DISCRETE_COUNT]; //离散输入数据区，每项只能保存0或1
extern uint16_t md_holding_registers[MD_HOLDING_COUNT]; //保持寄存器数据区，每项16位，可读写
extern uint16_t md_input_registers[MD_INPUT_COUNT]; //输入寄存器数据区，每项16位，只读
//四个数据区内容存储
void md_exchange(uint8_t area, uint16_t address, uint8_t type, const void *data, uint16_t count); //转换数据并写入指定Modbus数据区

//添加功能码和异常码
#define MD_FC_READ_COILS 0x01U //读取线圈
#define MD_FC_READ_DISCRETE_INPUTS 0x02U //读取离散输入
#define MD_FC_READ_HOLDING_REGISTERS 0x03U //读取保持寄存器
#define MD_FC_READ_INPUT_REGISTERS 0x04U //读取输入寄存器
#define MD_FC_WRITE_SINGLE_COIL 0x05U //写单个线圈
#define MD_FC_WRITE_SINGLE_REGISTER 0x06U //写单个保持寄存器
#define MD_FC_WRITE_MULTIPLE_COILS 0x0FU //写多个线圈
#define MD_FC_WRITE_MULTIPLE_REGISTERS 0x10U //写多个保持寄存器
#define MD_FC_REPORT_SLAVE_ID 0x11U //报告从机标识
#define MD_FC_READ_WRITE_MULTIPLE_REGISTERS 0x17U //读写多个保持寄存器

#define MD_EX_ILLEGAL_FUNCTION 0x01U //不支持该功能码
#define MD_EX_ILLEGAL_ADDRESS 0x02U //寄存器或线圈地址非法
#define MD_EX_ILLEGAL_VALUE 0x03U //请求数量、字节数或参数值非法
#define MD_EX_DEVICE_FAILURE 0x04U //从机执行请求时发生内部错误
#define MD_EX_DEVICE_BUSY 0x06U //从机正忙，暂时不能处理请求

#endif

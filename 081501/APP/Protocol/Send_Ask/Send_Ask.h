#ifndef __SEND_ASK_H
#define __SEND_ASK_H

#include "HeaderFiles.h"

#define BW_STATE_IDLE 0U //自定义报文底层空闲，可以接收新报文
#define BW_STATE_RECEIVE 1U //已经保存十六进制文本，等待转换并解析
#define BW_STATE_REQUEST 2U //已经得到合法请求，等待APP_Task.c处理业务
#define BW_STATE_REPLY 3U //应用层已经填写回复，等待底层组帧
#define BW_STATE_SEND 4U //完整十六进制文本回复已经生成，等待RS485发送

#define BW_REPLY_SIZE 260U //完整十六进制文本回复数组大小，包含字符串结束符
#define BW_BINARY_SIZE 128U //帧从十六进制文本还原为二进制后的最大字节数
#define BW_CONTENT_SIZE 115U //请求或回复内容区允许保存的最大字节数

#define BW_VERSION 0x02U //初赛自定义报文协议版本
#define BW_DEVICE_ID_BROADCAST 0xFFFFU //广播设备ID，只用于寻找设备等广播命令

#define BW_TYPE_COMMAND 0x01U //上位机下发命令帧
#define BW_TYPE_ACK 0x02U //设备正常应答帧
#define BW_TYPE_HEARTBEAT 0x05U //设备心跳或广播寻找帧
#define BW_TYPE_ERROR 0xFFU //设备错误应答帧

#define BW_COMMAND_ERROR 0xEEEEU //统一错误应答命令字
#define BW_OK 0xFFU //无额外数据时正常应答内容固定为0xFF

#define BW_CONTENT_RAW 0U //直接追加原始字节，不执行数值转换
#define BW_CONTENT_U8 1U //追加8位无符号整数
#define BW_CONTENT_U16 2U //追加16位无符号整数，高字节在前
#define BW_CONTENT_U32 3U //追加32位无符号整数，高字节在前
#define BW_CONTENT_S32 4U //追加32位有符号整数，高字节在前
#define BW_CONTENT_FLOAT 5U //追加32位IEEE 754浮点数，高字节在前

typedef struct
{
    uint16_t device_id;//帧中的16位设备ID
    uint8_t type;//帧类型：命令、应答、心跳或错误
    uint16_t command;//16位命令字，高字节在前
    uint8_t content_len;//内容区字节数
    uint8_t version;//协议版本，当前固定为BW_VERSION
    uint8_t content[BW_CONTENT_SIZE];//已经去掉帧头、固定字段、CRC和帧尾的内容区
} BW_Frame_t;//一帧已经解析或等待发送的自定义报文

extern volatile uint8_t bw_state;//当前自定义报文底层状态
extern uint16_t bw_device_id;//当前自定义报文设备ID，由APP_Task初始化和修改
extern BW_Frame_t bw_request;//当前已经解析完成的自定义报文请求
extern BW_Frame_t bw_response;//当前等待组帧发送的自定义报文回复
extern char bw_reply[BW_REPLY_SIZE];//最终发送的十六进制文本自定义报文
extern uint16_t bw_reply_len;//bw_reply中不包含字符串结束符的有效字符数
extern uint8_t bw_content[BW_CONTENT_SIZE];//应用层逐项组装回复内容时使用的临时数组
extern uint16_t bw_content_len;//bw_content中已经组装完成的有效字节数

uint16_t bw_crc(const uint8_t *data, uint16_t length);//计算CRC-16/MODBUS数值，自定义报文发送时按高字节、低字节放入帧中
uint8_t bw_jie_xi(void);//识别并解析一次十六进制文本自定义报文，是本协议返回1，否则返回0
void bw_content_start(void);//开始组装一份新的自定义报文内容并清空bw_content_len
void bw_Content(uint8_t type, const void *data, uint16_t count);//按指定数据类型编码并追加到bw_content
bool bw_Reply(uint16_t device_id, uint8_t type, uint16_t command, const uint8_t *content, uint8_t content_len);//保存回复固定字段和内容，等待底层组帧
bool bw_Ok(uint16_t device_id, uint16_t command);//生成内容为0xFF的标准成功应答
bool bw_Error(uint16_t device_id);//生成命令字为0xEEEE的标准错误应答
void bw_reply_back(void);//组装并通过RS485发送当前自定义报文回复

void bw_content_Current_start(void);//以便于组装电流
#endif

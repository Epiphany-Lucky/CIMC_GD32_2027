#ifndef __SEND_ASK_H
#define __SEND_ASK_H

#include "HeaderFiles.h"

#define ASK_IDLE       0U     //空闲，当前没有待处理内容
#define ASK_RX         1U     //已经收到ASCII数据，等待解析
#define ASK_PARSE      2U     //协议帧解析成功，等待上层程序处理
#define ASK_REPLY      3U     //上层已经准备好回复内容，等待组帧
#define ASK_TX         4U     //回复帧已经生成，等待发送

#define ASK_BUF_SIZE   260U
#define ASK_BIN_SIZE   128U
#define ASK_DATA_SIZE  115U

#define ASK_VER        0x02U      //当前协议版本
#define ASK_ID_ALL     0xFFFFU    //广播地址，表示所有设备都可以接收

#define ASK_TYPE_CMD   0x01U      //上位机下发命令
#define ASK_TYPE_ACK   0x02U      //设备正常应答
#define ASK_TYPE_HB    0x05U      //心跳
#define ASK_TYPE_ERR   0xFFU      //错误应答

#define ASK_CMD_ERR    0xEEEEU    //错误回复使用命令码 0xEEEE
#define ASK_OK         0xFFU      //正常回复的数据内容使用 0xFF 表示成功

typedef struct
{
    uint16_t id;
    uint8_t type;
    uint16_t cmd;
    uint8_t len;
    uint8_t ver;
    uint8_t data[ASK_DATA_SIZE];
} Ask_t;//保存一帧解析后的内容

extern volatile uint8_t ask_sta;     //协议状态
extern Ask_t ask_rx;                 //保存解析成功的接收帧
extern Ask_t ask_tx_fr;              //保存准备发送的回复帧
extern char ask_tx_buf[ASK_BUF_SIZE];//最终准备通过串口发送的ASCII字符串
extern uint16_t ask_tx_len;          //这个字符串的有效字符数量

void Send_Ask(uint16_t dev_id);
bool Ask_Reply(uint16_t id, uint8_t type, uint16_t cmd, const uint8_t *data, uint8_t len);
bool Ask_Ok(uint16_t id, uint16_t cmd);
bool Ask_Err(uint16_t id);

#endif

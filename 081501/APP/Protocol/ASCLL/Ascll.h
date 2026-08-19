#ifndef __ASCLL_H
#define __ASCLL_H

#include "HeaderFiles.h"

#define AC_STATE_IDLE 0U //明文字符串底层空闲，可以接收新命令
#define AC_STATE_REQUEST 1U //已经解析出command命令，等待APP_Ascll.c处理业务
#define AC_STATE_REPLY 2U //应用层已经组装回复，等待通过RS485发送

#define AC_JIEXI_SIZE 256U //明文命令解析数组大小，包含字符串结束符
#define AC_COMMAND_SIZE 48U //command:后命令名称允许保存的最大长度，包含字符串结束符
#define AC_CONTENT_SIZE 192U //命令参数或回复内容允许保存的最大长度，包含字符串结束符
#define AC_REPLY_SIZE 256U //完整report回复数组大小，包含report:、换行和字符串结束符

typedef struct
{
    char command[AC_COMMAND_SIZE];//command:后、第一个等号或冒号前的命令名称
    char content[AC_CONTENT_SIZE];//第一个等号或冒号后的完整参数，没有分隔符时为空字符串
    uint16_t content_len;//参数区的实际字符数，不包含字符串结束符
    uint8_t has_content;//原始命令是否带有等号或冒号参数分隔符
} AC_Request_t;//一条已经完成拆分的明文字符串请求

extern volatile uint8_t ac_state;//当前明文字符串底层状态
extern char ac_jiexi[AC_JIEXI_SIZE];//去掉末尾CRLF后保存的本次完整明文命令
extern uint16_t ac_jiexi_len;//ac_jiexi中的有效字符数，不包含字符串结束符
extern AC_Request_t ac_request;//当前已经拆分完成的明文字符串请求
extern char ac_content[AC_CONTENT_SIZE];//逐项组装report内容时使用的临时字符串
extern uint16_t ac_content_len;//ac_content中的有效字符数，不包含字符串结束符
extern char ac_reply[AC_REPLY_SIZE];//最终等待RS485发送的report明文回复
extern uint16_t ac_reply_len;//ac_reply中的有效字符数，不包含字符串结束符

uint8_t ac_jie_xi(void);//识别command:明文字符串并拆出命令和参数，是本协议返回1，否则返回0
void ac_content_start(void);//开始组装一份新回复内容并清空ac_content_len
void ac_Content(const char *format, ...);//使用printf格式把内容追加到ac_content
void ac_Reply(const char *content);//自动添加report:和CRLF并生成完整明文回复
void ac_reply_back(void);//通过RS485发送ac_reply中的完整明文回复

#endif

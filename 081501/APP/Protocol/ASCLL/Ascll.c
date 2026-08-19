#include "Ascll.h"

volatile uint8_t ac_state = AC_STATE_IDLE;//当前明文字符串底层状态
char ac_jiexi[AC_JIEXI_SIZE];//去掉末尾CRLF后保存的本次完整明文命令
uint16_t ac_jiexi_len = 0U;//ac_jiexi中的有效字符数
AC_Request_t ac_request;//当前已经拆分完成的明文字符串请求
char ac_content[AC_CONTENT_SIZE];//应用层逐项组装回复内容时使用的临时字符串
uint16_t ac_content_len = 0U;//ac_content中的有效字符数
char ac_reply[AC_REPLY_SIZE];//最终等待RS485发送的report明文回复
uint16_t ac_reply_len = 0U;//ac_reply中的有效字符数

static uint8_t ac_is_printable(uint8_t value)//判断一个字节是否为允许出现在明文命令中的可打印ASCII字符
{
    return value >= 0x20U && value <= 0x7EU ? 1U : 0U;
}

static uint8_t ac_parse_request(void)//把ac_jiexi拆成命令名称和第一个等号或冒号后的完整参数
{
    const char prefix[] = "command:";
    uint16_t prefix_len = (uint16_t)(sizeof(prefix) - 1U);
    uint16_t command_len = 0U;
    uint16_t content_start;
    uint16_t i;

    memset(&ac_request, 0, sizeof(ac_request));
    if (ac_jiexi_len <= prefix_len || memcmp(ac_jiexi, prefix, prefix_len) != 0) return 0U;

    for (i = prefix_len; i < ac_jiexi_len && ac_jiexi[i] != '=' && ac_jiexi[i] != ':'; i++)
    {
        if (command_len >= AC_COMMAND_SIZE - 1U) return 0U;
        ac_request.command[command_len++] = ac_jiexi[i];
    }
    if (command_len == 0U) return 0U;
    ac_request.command[command_len] = '\0';

    if (i < ac_jiexi_len && (ac_jiexi[i] == '=' || ac_jiexi[i] == ':'))
    {
        ac_request.has_content = 1U;
        content_start = (uint16_t)(i + 1U);
        ac_request.content_len = (uint16_t)(ac_jiexi_len - content_start);
        if (ac_request.content_len >= AC_CONTENT_SIZE) return 0U;
        memcpy(ac_request.content, &ac_jiexi[content_start], ac_request.content_len);
        ac_request.content[ac_request.content_len] = '\0';
    }

    ac_state = AC_STATE_REQUEST;
    return 1U;
}

uint8_t ac_jie_xi(void)//识别RS485接收区中的command:明文字符串并拆出命令和参数
{
    uint16_t length;
    uint16_t i;

    if (RS485_Flag == 0U) return 0U;
    if (RS485_Len < 8U || RS485_Len >= AC_JIEXI_SIZE || memcmp(RS485_Buffer, "command:", 8U) != 0) return 0U;

    length = RS485_Len;
    if (length >= 2U && RS485_Buffer[length - 2U] == '\r' && RS485_Buffer[length - 1U] == '\n') length -= 2U;//兼容并去掉去年正式题要求的CRLF
    else if (length >= 1U && (RS485_Buffer[length - 1U] == '\r' || RS485_Buffer[length - 1U] == '\n')) length--;//额外兼容只发送一个换行字符的串口工具

    if (length < 8U || length >= AC_JIEXI_SIZE) return 0U;
    for (i = 0U; i < length; i++)
    {
        if (ac_is_printable(RS485_Buffer[i]) == 0U) return 0U;//二进制数据、控制字符和乱码不能占用明文协议
    }

    memcpy(ac_jiexi, RS485_Buffer, length);
    ac_jiexi[length] = '\0';
    ac_jiexi_len = length;
    RS485_Flag = 0U;//已经确认属于command明文协议，释放串口接收区
    RS485_Len = 0U;

    if (ac_parse_request() == 0U)
    {
        ac_state = AC_STATE_REQUEST;//格式属于command协议但内容非法，交给APP_Ascll.c回复error
        memset(&ac_request, 0, sizeof(ac_request));
    }
    return 1U;
}

void ac_content_start(void)//开始组装一份新的明文回复内容
{
    ac_content_len = 0U;
    ac_content[0] = '\0';
}

void ac_Content(const char *format, ...)//使用printf格式把新内容追加到ac_content末尾
{
    va_list args;
    int written;
    uint16_t remain;

    if (format == NULL || ac_content_len >= AC_CONTENT_SIZE - 1U) return;
    remain = (uint16_t)(AC_CONTENT_SIZE - ac_content_len);
    va_start(args, format);
    written = vsnprintf(&ac_content[ac_content_len], remain, format, args);
    va_end(args);

    if (written < 0)
    {
        ac_content[ac_content_len] = '\0';
        return;
    }
    if ((uint16_t)written >= remain) ac_content_len = AC_CONTENT_SIZE - 1U;//内容过长时保留已经安全写入的截断字符串
    else ac_content_len = (uint16_t)(ac_content_len + (uint16_t)written);
}

void ac_Reply(const char *content)//生成去年正式题要求的report:内容加CRLF完整回复
{
    int written;

    if (content == NULL) content = "";
    written = snprintf(ac_reply, AC_REPLY_SIZE, "report:%s\r\n", content);
    if (written < 0)
    {
        ac_reply_len = 0U;
        ac_reply[0] = '\0';
        return;
    }
    ac_reply_len = (uint16_t)written;
    if (ac_reply_len >= AC_REPLY_SIZE) ac_reply_len = AC_REPLY_SIZE - 1U;
    ac_reply[ac_reply_len] = '\0';
    ac_state = AC_STATE_REPLY;
}

void ac_reply_back(void)//通过RS485发送ac_reply中的完整可打印字符串
{
    if (ac_state == AC_STATE_REPLY && ac_reply_len != 0U) RS485_Printf("%s", ac_reply);
    ac_state = AC_STATE_IDLE;
    ac_reply_len = 0U;
    ac_content_len = 0U;
    ac_reply[0] = '\0';
    ac_content[0] = '\0';
}

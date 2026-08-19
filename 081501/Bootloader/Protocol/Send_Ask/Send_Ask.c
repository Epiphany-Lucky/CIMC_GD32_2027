#include "Send_Ask.h"

volatile uint8_t ask_sta = ASK_IDLE;

Ask_t ask_rx;
Ask_t ask_tx_fr;

char ask_tx_buf[ASK_BUF_SIZE];
uint16_t ask_tx_len;

//保存从 RS-485 接收到的 ASCII 十六进制字符
static uint8_t asc_buf[ASK_BUF_SIZE];
static uint16_t asc_len;

//保存 ASCII 转换后的二进制数据
static uint8_t bin_buf[ASK_BIN_SIZE];
static uint16_t bin_len;

//将0-15的字符转成0-15的数
static uint8_t hex_val(uint8_t ch)
{
    if (ch >= '0' && ch <= '9')
    {
        return ch - '0';
    }

    if (ch >= 'A' && ch <= 'F')
    {
        return ch - 'A' + 10U;
    }

    if (ch >= 'a' && ch <= 'f')
    {
        return ch - 'a' + 10U;
    }

    return 0xFFU;
}

//判断是不是合法的十六进制字符串
static bool is_hex(const uint8_t *buf, uint16_t len)
{
    uint16_t i;

    if (buf == 0 || len == 0U || (len % 2U) != 0U)
    {
        return false;
    }

    for (i = 0U; i < len; i++)
    {
        if (hex_val(buf[i]) == 0xFFU)
        {
            return false;
        }
    }

    return true;
}

//ASCII转成二进制字节
static bool asc_to_bin(void)
{
    uint16_t i;
    uint8_t h;     // high 高4位对应的十六进制数值
    uint8_t l;     // low  低4位对应的十六进制数值

    if (!is_hex(asc_buf, asc_len))
    {
        return false;
    }

    bin_len = asc_len / 2U;

    if (bin_len > ASK_BIN_SIZE)
    {
        return false;
    }

    for (i = 0U; i < bin_len; i++)
    {
        h = hex_val(asc_buf[i * 2U]);
        l = hex_val(asc_buf[i * 2U + 1U]);
        bin_buf[i] = (uint8_t)((h << 4U) | l);
    }

    return true;
}

//一个字节转成两个ASCII字符
static void byte_to_asc(uint8_t val, char *out)
{
    static const char tab[] = "0123456789ABCDEF";

    out[0] = tab[(val >> 4U) & 0x0FU];
    out[1] = tab[val & 0x0FU];
}

//解析和检查接受帧
static bool parse_frame(uint16_t dev_id)
{
    uint16_t crc_get;
    uint16_t crc_cal;
    uint16_t id;
    uint8_t len;
    uint16_t i;

    if (!asc_to_bin())
    {
        ask_sta = ASK_IDLE;
        return false;
    }

    if (bin_len < 13U)
    {
        ask_sta = ASK_IDLE;
        return false;
    }

    if (bin_buf[0] != 0xA5U || bin_buf[1] != 0xB6U) //检查帧头必须是A5B6
    {
        ask_sta = ASK_IDLE;
        return false;
    }

    if (bin_buf[bin_len - 2U] != 0xB6U || bin_buf[bin_len - 1U] != 0xA5U)//检查帧尾必须是B6A5
    {
        ask_sta = ASK_IDLE;
        return false;
    }

    id = ((uint16_t)bin_buf[2] << 8U) | bin_buf[3];//提取设备ID

    if (id != dev_id && id != ASK_ID_ALL)
    {
        ask_sta = ASK_IDLE;
        return false;
    }

    len = bin_buf[7];

    if ((uint16_t)(len + 13U) != bin_len)//检查总长度
    {
        Ask_Err(id);
        return false;
    }

    if (len > ASK_DATA_SIZE)
    {
        Ask_Err(id);
        return false;
    }

    if (bin_buf[8] != ASK_VER)
    {
        Ask_Err(id);
        return false;
    }

    crc_get = ((uint16_t)bin_buf[9U + len] << 8U) | bin_buf[10U + len];//读取CRC
    crc_cal = Boot_Crc16Calc(bin_buf, (uint32_t)(9U + len));//重新计算CRC

    if (crc_get != crc_cal)
    {
        Ask_Err(id);
        return false;
    }

    ask_rx.id = id;
    ask_rx.type = bin_buf[4];
    ask_rx.cmd = ((uint16_t)bin_buf[5] << 8U) | bin_buf[6];
    ask_rx.len = len;
    ask_rx.ver = bin_buf[8];

    for (i = 0U; i < len; i++)
    {
        ask_rx.data[i] = bin_buf[9U + i];
    }

    ask_sta = ASK_PARSE;
    return true;
}

//组帧
static bool make_frame(void)
{
    uint8_t bin[ASK_BIN_SIZE];    //保存生成过程中的二进制帧
    uint16_t pos;                 //表示当前写到哪个位置
    uint16_t i;
    uint16_t crc;

    if (ask_tx_fr.len > ASK_DATA_SIZE)
    {
        ask_sta = ASK_IDLE;
        return false;
    }

    pos = 0U;

    bin[pos++] = 0xA5U;
    bin[pos++] = 0xB6U;
    bin[pos++] = (uint8_t)(ask_tx_fr.id >> 8U);//id
    bin[pos++] = (uint8_t)ask_tx_fr.id;
    bin[pos++] = ask_tx_fr.type;//类型
    bin[pos++] = (uint8_t)(ask_tx_fr.cmd >> 8U);
    bin[pos++] = (uint8_t)ask_tx_fr.cmd;
    bin[pos++] = ask_tx_fr.len;
    bin[pos++] = ASK_VER;

    for (i = 0U; i < ask_tx_fr.len; i++)
    {
        bin[pos++] = ask_tx_fr.data[i];
    }//写入内容

    crc = Boot_Crc16Calc(bin, pos);

    bin[pos++] = (uint8_t)(crc >> 8U);
    bin[pos++] = (uint8_t)crc;
    bin[pos++] = 0xB6U;
    bin[pos++] = 0xA5U;

    ask_tx_len = pos * 2U;

    if (ask_tx_len >= ASK_BUF_SIZE)
    {
        ask_sta = ASK_IDLE;
        return false;
    }

    for (i = 0U; i < pos; i++)//转成asc
    {
        byte_to_asc(bin[i], &ask_tx_buf[i * 2U]);
    }

    ask_tx_buf[ask_tx_len] = '\0';
    ask_sta = ASK_TX;

    return true;
}

//准备回复
bool Ask_Reply(uint16_t id, uint8_t type, uint16_t cmd, const uint8_t *data, uint8_t len)
{
    uint16_t i;

    if (len > ASK_DATA_SIZE)
    {
        return false;
    }

    if (data == 0 && len > 0U)
    {
        return false;
    }

    ask_tx_fr.id = id;
    ask_tx_fr.type = type;
    ask_tx_fr.cmd = cmd;
    ask_tx_fr.len = len;
    ask_tx_fr.ver = ASK_VER;

    for (i = 0U; i < len; i++)
    {
        ask_tx_fr.data[i] = data[i];
    }

    ask_sta = ASK_REPLY;
    return true;
}


//准备成功回复
bool Ask_Ok(uint16_t id, uint16_t cmd)
{
    uint8_t ok;

    ok = ASK_OK;
    return Ask_Reply(id, ASK_TYPE_ACK, cmd, &ok, 1U);
}


//准备错误回复
bool Ask_Err(uint16_t id)
{
    return Ask_Reply(id, ASK_TYPE_ERR, ASK_CMD_ERR, 0, 0U);
}


//总调度函数
void Send_Ask(uint16_t dev_id)
{
    uint16_t i;

    if (RS485_Flag == 1U)
    {
        if (RS485_Len < ASK_BUF_SIZE && is_hex(RS485_Buffer, RS485_Len))
        {
            asc_len = RS485_Len;

            for (i = 0U; i < asc_len; i++)
            {
                asc_buf[i] = RS485_Buffer[i];
            }

            ask_sta = ASK_RX;
        }
        else
        {
            ask_sta = ASK_IDLE;
        }

        RS485_Flag = 0U;
        RS485_Len = 0U;
    }

    if (ask_sta == ASK_RX)
    {
        parse_frame(dev_id);
    }

    if (ask_sta == ASK_REPLY)
    {
        make_frame();
    }

    if (ask_sta == ASK_TX)
    {
        RS485_Printf("%s", ask_tx_buf);
        ask_sta = ASK_IDLE;
    }
}

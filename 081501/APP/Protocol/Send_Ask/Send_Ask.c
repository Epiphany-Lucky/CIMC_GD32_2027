#include "Send_Ask.h"

volatile uint8_t bw_state = BW_STATE_IDLE;//当前自定义报文底层状态
uint16_t bw_device_id = 1U;//赛前默认设备ID，上电后由APP_Task读取Boot参数覆盖
BW_Frame_t bw_request;//当前已经解析完成的自定义报文请求
BW_Frame_t bw_response;//当前等待组帧发送的自定义报文回复
char bw_reply[BW_REPLY_SIZE];//最终发送的十六进制文本自定义报文
uint16_t bw_reply_len = 0U;//bw_reply中的有效字符数
uint8_t bw_content[BW_CONTENT_SIZE];//应用层组装回复内容使用的临时数组
uint16_t bw_content_len = 0U;//bw_content中的有效字节数

static uint8_t bw_ascii[BW_REPLY_SIZE];//保存本次收到的十六进制文本
static uint16_t bw_ascii_len = 0U;//本次十六进制文本的字符数
static uint8_t bw_binary[BW_BINARY_SIZE];//保存十六进制文本转换后的二进制帧
static uint16_t bw_binary_len = 0U;//本次二进制帧的字节数
static uint8_t bw_ignore_frame = 0U;//当前帧属于其他设备时置1，用于总线静默且不打印none

static uint8_t bw_hex_value(uint8_t character)//把一个十六进制字符转换为0～15，非法字符返回0xFF
{
    if (character >= '0' && character <= '9') return (uint8_t)(character - '0');
    if (character >= 'A' && character <= 'F') return (uint8_t)(character - 'A' + 10U);
    if (character >= 'a' && character <= 'f') return (uint8_t)(character - 'a' + 10U);
    return 0xFFU;
}

static uint8_t bw_is_hex_text(const uint8_t *data, uint16_t length)//判断数组是否为偶数个纯十六进制字符
{
    uint16_t i;

    if (data == 0 || length == 0U || (length & 1U) != 0U) return 0U;

    for (i = 0U; i < length; i++)
    {
        if (bw_hex_value(data[i]) == 0xFFU) return 0U;
    }

    return 1U;
}

static uint8_t bw_ascii_to_binary(void)//把收到的两个十六进制字符还原为一个二进制字节
{
    uint16_t i;

    if (bw_is_hex_text(bw_ascii, bw_ascii_len) == 0U) return 0U;
    bw_binary_len = bw_ascii_len / 2U;
    if (bw_binary_len > BW_BINARY_SIZE) return 0U;

    for (i = 0U; i < bw_binary_len; i++)
    {
        bw_binary[i] = (uint8_t)((bw_hex_value(bw_ascii[i * 2U]) << 4U) | bw_hex_value(bw_ascii[i * 2U + 1U]));
    }

    return 1U;
}

static void bw_byte_to_ascii(uint8_t value, char *output)//把一个二进制字节转换为两个大写十六进制字符
{
    static const char table[] = "0123456789ABCDEF";

    output[0] = table[(value >> 4U) & 0x0FU];
    output[1] = table[value & 0x0FU];
}

uint16_t bw_crc(const uint8_t *data, uint16_t length)//计算CRC-16/MODBUS，自定义报文最终按高字节、低字节发送
{
    uint16_t crc = 0xFFFFU;
    uint16_t i;
    uint8_t bit;

    if (data == 0 && length != 0U) return 0U;

    for (i = 0U; i < length; i++)
    {
        crc ^= data[i];

        for (bit = 0U; bit < 8U; bit++)
        {
            crc = (crc & 1U) != 0U ? (uint16_t)((crc >> 1U) ^ 0xA001U) : (uint16_t)(crc >> 1U);
        }
    }

    return crc;
}

static uint8_t bw_parse_frame(void)//校验固定格式、设备ID、长度、版本和CRC并填写bw_request
{
    uint16_t received_crc;
    uint16_t calculated_crc;
    uint16_t device_id;
    uint8_t content_len;
    uint16_t i;

    if (bw_ascii_to_binary() == 0U || bw_binary_len < 13U)
    {
        bw_state = BW_STATE_IDLE;
        return 0U;
    }

    if (bw_binary[0] != 0xA5U || bw_binary[1] != 0xB6U || bw_binary[bw_binary_len - 2U] != 0xB6U || bw_binary[bw_binary_len - 1U] != 0xA5U)
    {
        bw_state = BW_STATE_IDLE;
        return 0U;
    }

    device_id = (uint16_t)(((uint16_t)bw_binary[2] << 8U) | bw_binary[3]);
    if (device_id != bw_device_id && device_id != BW_DEVICE_ID_BROADCAST)
    {
        bw_ignore_frame = 1U;
        bw_state = BW_STATE_IDLE;//其他设备的合法总线报文必须静默，不回复none也不产生错误帧
        return 0U;
    }

    content_len = bw_binary[7];
    if (content_len > BW_CONTENT_SIZE || (uint16_t)(content_len + 13U) != bw_binary_len || bw_binary[8] != BW_VERSION)
    {
        (void)bw_Error(device_id);
        return 0U;
    }

    received_crc = (uint16_t)(((uint16_t)bw_binary[9U + content_len] << 8U) | bw_binary[10U + content_len]);
    calculated_crc = bw_crc(bw_binary, (uint16_t)(9U + content_len));
    if (received_crc != calculated_crc)
    {
        (void)bw_Error(device_id);
        return 0U;
    }

    bw_request.device_id = device_id;
    bw_request.type = bw_binary[4];
    bw_request.command = (uint16_t)(((uint16_t)bw_binary[5] << 8U) | bw_binary[6]);
    bw_request.content_len = content_len;
    bw_request.version = bw_binary[8];

    for (i = 0U; i < content_len; i++) bw_request.content[i] = bw_binary[9U + i];

    bw_state = BW_STATE_REQUEST;
    return 1U;
}

static uint8_t bw_make_frame(void)//把bw_response组装为带帧头、CRC和帧尾的十六进制文本
{
    uint8_t binary[BW_BINARY_SIZE];
    uint16_t position = 0U;
    uint16_t crc;
    uint16_t i;

    if (bw_response.content_len > BW_CONTENT_SIZE) return 0U;

    binary[position++] = 0xA5U;
    binary[position++] = 0xB6U;
    binary[position++] = (uint8_t)(bw_response.device_id >> 8U);
    binary[position++] = (uint8_t)bw_response.device_id;
    binary[position++] = bw_response.type;
    binary[position++] = (uint8_t)(bw_response.command >> 8U);
    binary[position++] = (uint8_t)bw_response.command;
    binary[position++] = bw_response.content_len;
    binary[position++] = BW_VERSION;

    for (i = 0U; i < bw_response.content_len; i++) binary[position++] = bw_response.content[i];

    crc = bw_crc(binary, position);
    binary[position++] = (uint8_t)(crc >> 8U);//自定义报文CRC先放高字节，与Modbus RTU发送顺序不同
    binary[position++] = (uint8_t)crc;//自定义报文CRC后放低字节
    binary[position++] = 0xB6U;
    binary[position++] = 0xA5U;

    bw_reply_len = position * 2U;
    if (bw_reply_len >= BW_REPLY_SIZE) return 0U;

    for (i = 0U; i < position; i++) bw_byte_to_ascii(binary[i], &bw_reply[i * 2U]);

    bw_reply[bw_reply_len] = '\0';
    bw_state = BW_STATE_SEND;
    return 1U;
}

void bw_content_start(void)//清空上一条回复内容的有效长度
{
    bw_content_len = 0U;
}

void bw_content_Current_start(void)
{
    bw_content_len = 1U;
}

void bw_Content(uint8_t type, const void *data, uint16_t count)//把常用数值按自定义报文大端格式追加到bw_content
{
    const uint8_t *values8 = (const uint8_t *)data;
    const uint16_t *values16 = (const uint16_t *)data;
    const uint32_t *values32 = (const uint32_t *)data;
    uint32_t value32;
    uint16_t i;

    if (data == 0 || count == 0U) return;

    for (i = 0U; i < count; i++)
    {
        if (type == BW_CONTENT_RAW || type == BW_CONTENT_U8)
        {
            if (bw_content_len + 1U > BW_CONTENT_SIZE) return;
            bw_content[bw_content_len++] = values8[i];
        }
        else if (type == BW_CONTENT_U16)
        {
            if (bw_content_len + 2U > BW_CONTENT_SIZE) return;
            bw_content[bw_content_len++] = (uint8_t)(values16[i] >> 8U);
            bw_content[bw_content_len++] = (uint8_t)values16[i];
        }
        else if (type == BW_CONTENT_U32 || type == BW_CONTENT_S32 || type == BW_CONTENT_FLOAT)
        {
            if (bw_content_len + 4U > BW_CONTENT_SIZE) return;
            memcpy(&value32, &values32[i], sizeof(value32));
            bw_content[bw_content_len++] = (uint8_t)(value32 >> 24U);
            bw_content[bw_content_len++] = (uint8_t)(value32 >> 16U);
            bw_content[bw_content_len++] = (uint8_t)(value32 >> 8U);
            bw_content[bw_content_len++] = (uint8_t)value32;
        }
        else
        {
            return;
        }
    }
}

bool bw_Reply(uint16_t device_id, uint8_t type, uint16_t command, const uint8_t *content, uint8_t content_len)//保存一条待发送回复
{
    uint16_t i;

    if (content_len > BW_CONTENT_SIZE || (content == 0 && content_len != 0U)) return false;

    bw_response.device_id = device_id;
    bw_response.type = type;
    bw_response.command = command;
    bw_response.content_len = content_len;
    bw_response.version = BW_VERSION;
    for (i = 0U; i < content_len; i++) bw_response.content[i] = content[i];

    bw_state = BW_STATE_REPLY;
    return true;
}

bool bw_Ok(uint16_t device_id, uint16_t command)//生成内容为0xFF的标准成功应答
{
    uint8_t ok = BW_OK;

    return bw_Reply(device_id, BW_TYPE_ACK, command, &ok, 1U);
}

bool bw_Error(uint16_t device_id)//生成统一错误应答
{
    return bw_Reply(device_id, BW_TYPE_ERROR, BW_COMMAND_ERROR, 0, 0U);
}

void bw_reply_back(void)//组帧并通过当前USART1和RS485方向控制发送十六进制文本
{
    if (bw_state == BW_STATE_REPLY && bw_make_frame() == 0U)
    {
        bw_state = BW_STATE_IDLE;
        bw_reply_len = 0U;
        return;
    }

    if (bw_state == BW_STATE_SEND)
    {
        RS485_Printf("%s", bw_reply);//自定义报文全为可打印十六进制字符，可以安全复用RS485_Printf
        bw_state = BW_STATE_IDLE;
        bw_reply_len = 0U;
        bw_content_len = 0U;
    }
}

uint8_t bw_jie_xi(void)//识别并解析RS485接收区中的十六进制文本自定义报文
{
    uint16_t i;
    uint8_t claimed = 0U;

    if (RS485_Flag != 0U)
    {
        bw_ignore_frame = 0U;
        if (RS485_Len >= 4U && RS485_Len < BW_REPLY_SIZE && bw_is_hex_text(RS485_Buffer, RS485_Len) != 0U &&
            bw_hex_value(RS485_Buffer[0]) == 0x0AU && bw_hex_value(RS485_Buffer[1]) == 0x05U &&
            bw_hex_value(RS485_Buffer[2]) == 0x0BU && bw_hex_value(RS485_Buffer[3]) == 0x06U)
        {
            claimed = 1U;
            bw_ascii_len = RS485_Len;
            for (i = 0U; i < bw_ascii_len; i++) bw_ascii[i] = RS485_Buffer[i];
            bw_state = BW_STATE_RECEIVE;
            RS485_Flag = 0U;//只有确认A5B6自定义报文后才释放接收区
            RS485_Len = 0U;
        }
        else
        {
            return 0U;//不是本协议，保留接收区交给End_Task继续判断
        }
    }

    if (bw_state == BW_STATE_RECEIVE) (void)bw_parse_frame();
    if (bw_state == BW_STATE_REPLY) bw_reply_back();//格式、长度、版本或CRC错误时立即发送已经生成的错误帧
    if (bw_ignore_frame != 0U) claimed = 1U;//其他设备的A5B6报文仍由本协议占用，但保持静默
    return claimed;
}

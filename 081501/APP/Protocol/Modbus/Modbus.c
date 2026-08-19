#include "Modbus.h"
//解析存储
uint8_t md_jiexi[MD_JIEXI_SIZE]; //存储收到的Modbus原始报文
uint16_t md_jiexi_len = 0U; //收到的Modbus报文实际长度
MD_Request_t md_request; //当前已经解析完成的Modbus请求
//回复组装
uint8_t md_address = 0x01U; //当前Modbus从机地址
uint8_t md_reply[MD_REPLY_SIZE]; //存储组装完成的Modbus回复报文
uint16_t md_reply_len = 0U; //Modbus回复报文实际长度
//回复的内容部分组装
uint8_t md_content[MD_CONTENT_SIZE]; //存储Modbus回复的内容部分
uint16_t md_content_len = 0U; //Modbus回复内容的实际长度

//定义四类数据区数组
uint8_t md_coils[MD_COIL_COUNT]; //线圈数据区，每项保存0或1
uint8_t md_discrete_inputs[MD_DISCRETE_COUNT]; //离散输入数据区，每项保存0或1
uint16_t md_holding_registers[MD_HOLDING_COUNT]; //保持寄存器数据区，每项16位，可读写
uint16_t md_input_registers[MD_INPUT_COUNT]; //输入寄存器数据区，每项16位，只读

static uint8_t md_function_likely(uint8_t function)//判断功能码是否属于常见Modbus请求
{
    switch (function)
    {
        case 0x01U:
        case 0x02U:
        case 0x03U:
        case 0x04U:
        case 0x05U:
        case 0x06U:
        case 0x0FU:
        case 0x10U:
        case 0x11U:
        case 0x16U:
        case 0x17U:
        case 0x2BU:
            return 1U;

        default:
            return 0U;
    }
}

uint8_t md_is_rtu_candidate(void)//判断当前串口数据是否像Modbus RTU，用于错误CRC和非本站请求静默丢弃
{
    uint8_t frame[MD_JIEXI_SIZE];
    uint16_t i;
    uint16_t frame_len = 0U;
    uint16_t crc_get;
    uint8_t high_nibble = 0U;
    uint8_t nibble;
    uint8_t have_high = 0U;

    if (RS485_Flag == 0U || RS485_Len < 4U || RS485_Len > MD_JIEXI_SIZE)
    {
        return 0U;
    }

    if (RS485_Buffer[0] == 0xA5U && RS485_Buffer[1] == 0xB6U)//自定义报文必须交给Send_Ask处理
    {
        return 0U;
    }

    crc_get = (uint16_t)RS485_Buffer[RS485_Len - 2U] | ((uint16_t)RS485_Buffer[RS485_Len - 1U] << 8U);
    if (RS485_Buffer[0] <= 247U && (md_function_likely(RS485_Buffer[1]) != 0U || crc_get == md_crc(RS485_Buffer, RS485_Len - 2U)))
    {
        return 1U;//二进制RTU即使CRC错误或不是本机地址也应保持静默
    }

    for (i = 0U; i < RS485_Len; i++)//继续检查十六进制文本形式的RTU
    {
        if (RS485_Buffer[i] >= '0' && RS485_Buffer[i] <= '9') nibble = (uint8_t)(RS485_Buffer[i] - '0');
        else if (RS485_Buffer[i] >= 'A' && RS485_Buffer[i] <= 'F') nibble = (uint8_t)(RS485_Buffer[i] - 'A' + 10U);
        else if (RS485_Buffer[i] >= 'a' && RS485_Buffer[i] <= 'f') nibble = (uint8_t)(RS485_Buffer[i] - 'a' + 10U);
        else if (RS485_Buffer[i] == ' ' || RS485_Buffer[i] == '\r' || RS485_Buffer[i] == '\n' || RS485_Buffer[i] == '\t') continue;
        else return 0U;//包含非十六进制字符的普通字符串不是Modbus

        if (have_high == 0U)
        {
            high_nibble = nibble;
            have_high = 1U;
        }
        else
        {
            if (frame_len >= MD_JIEXI_SIZE) return 0U;
            frame[frame_len++] = (uint8_t)((high_nibble << 4U) | nibble);
            have_high = 0U;
        }
    }

    if (have_high != 0U || frame_len < 4U || frame[0] > 247U) return 0U;
    if (frame[0] == 0xA5U && frame[1] == 0xB6U) return 0U;//排除文本形式的自定义报文

    crc_get = (uint16_t)frame[frame_len - 2U] | ((uint16_t)frame[frame_len - 1U] << 8U);
    return (md_function_likely(frame[1]) != 0U || crc_get == md_crc(frame, frame_len - 2U)) ? 1U : 0U;
}

//解析函数
uint8_t md_jie_xi(void)//识别并保存二进制或十六进制文本形式的Modbus RTU请求
{
    uint16_t i;
    uint16_t len;
    uint16_t crc_get;
    uint16_t crc_cal;
    uint16_t out_len = 0U;
    uint8_t nibble;
    uint8_t high_nibble = 0U;
    uint8_t have_high = 0U;

    md_jiexi_len = 0U;//默认本次解析失败
    memset(&md_request, 0, sizeof(md_request));//清除上一帧请求的解析结果

    if (RS485_Flag == 0U)//串口没有收到完整数据
    {
        return 0U;
    }

    len = RS485_Len;
    if (len < 4U || len > MD_JIEXI_SIZE)//Modbus RTU至少包含地址、功能码和两字节CRC
    {
        return 0U;
    }

    //先按照标准二进制Modbus RTU检查
    if (!(RS485_Buffer[0] == 0xA5U && RS485_Buffer[1] == 0xB6U &&
          RS485_Buffer[len - 2U] == 0xB6U && RS485_Buffer[len - 1U] == 0xA5U))//排除二进制自定义报文
    {
        crc_get = (uint16_t)RS485_Buffer[len - 2U] | ((uint16_t)RS485_Buffer[len - 1U] << 8U);
        crc_cal = md_crc(RS485_Buffer, len - 2U);

        if (crc_get == crc_cal && (RS485_Buffer[0] == md_address || RS485_Buffer[0] == 0U))
        {
            for (i = 0U; i < len; i++)
            {
                md_jiexi[i] = RS485_Buffer[i];
            }

            md_jiexi_len = len;
        }
    }

    //二进制检查失败后，尝试把十六进制文本转换成二进制RTU
    if (md_jiexi_len == 0U)
    {
        for (i = 0U; i < len; i++)
        {
            if (RS485_Buffer[i] >= '0' && RS485_Buffer[i] <= '9')
            {
                nibble = (uint8_t)(RS485_Buffer[i] - '0');
            }
            else if (RS485_Buffer[i] >= 'A' && RS485_Buffer[i] <= 'F')
            {
                nibble = (uint8_t)(RS485_Buffer[i] - 'A' + 10U);
            }
            else if (RS485_Buffer[i] >= 'a' && RS485_Buffer[i] <= 'f')
            {
                nibble = (uint8_t)(RS485_Buffer[i] - 'a' + 10U);
            }
            else if (RS485_Buffer[i] == ' ' || RS485_Buffer[i] == '\r' ||
                     RS485_Buffer[i] == '\n' || RS485_Buffer[i] == '\t')
            {
                continue;//忽略空格、换行和制表符
            }
            else
            {
                return 0U;//普通字符串不是Modbus RTU
            }

            if (have_high == 0U)
            {
                high_nibble = nibble;
                have_high = 1U;
            }
            else
            {
                if (out_len >= MD_JIEXI_SIZE)
                {
                    return 0U;
                }

                md_jiexi[out_len++] = (uint8_t)((high_nibble << 4U) | nibble);
                have_high = 0U;
            }
        }

        if (have_high != 0U || out_len < 4U)//十六进制字符必须成对出现
        {
            return 0U;
        }

        if (md_jiexi[0] == 0xA5U && md_jiexi[1] == 0xB6U &&
            md_jiexi[out_len - 2U] == 0xB6U && md_jiexi[out_len - 1U] == 0xA5U)//排除文本形式的自定义报文
        {
            return 0U;
        }

        crc_get = (uint16_t)md_jiexi[out_len - 2U] | ((uint16_t)md_jiexi[out_len - 1U] << 8U);
        crc_cal = md_crc(md_jiexi, out_len - 2U);

        if (crc_get != crc_cal)//文本转换后的RTU校验失败
        {
            return 0U;
        }

        if (md_jiexi[0] != md_address && md_jiexi[0] != 0U)//不是本机地址或广播地址
        {
            return 0U;
        }

        md_jiexi_len = out_len;
    }

    //把统一的二进制RTU请求直接提取到全局结构体
    md_request.address = md_jiexi[0];
    md_request.function = md_jiexi[1];
    md_request.data = &md_jiexi[2];
    md_request.data_len = md_jiexi_len - 4U;//不包含地址、功能码和两字节CRC

    switch (md_request.function)
    {
        case 0x01U:
        case 0x02U:
        case 0x03U:
        case 0x04U:
            if (md_request.data_len >= 4U)
            {
                md_request.read_address = ((uint16_t)md_jiexi[2] << 8U) | md_jiexi[3];
                md_request.read_quantity = ((uint16_t)md_jiexi[4] << 8U) | md_jiexi[5];
            }
            break;

        case 0x05U:
        case 0x06U:
            if (md_request.data_len >= 4U)
            {
                md_request.write_address = ((uint16_t)md_jiexi[2] << 8U) | md_jiexi[3];
                md_request.value = ((uint16_t)md_jiexi[4] << 8U) | md_jiexi[5];
            }
            break;

        case 0x0FU:
        case 0x10U:
            if (md_request.data_len >= 5U)
            {
                md_request.write_address = ((uint16_t)md_jiexi[2] << 8U) | md_jiexi[3];
                md_request.write_quantity = ((uint16_t)md_jiexi[4] << 8U) | md_jiexi[5];
                md_request.byte_count = md_jiexi[6];
                md_request.data = &md_jiexi[7];
                md_request.data_len = md_jiexi_len - 9U;//只保留真正的批量写入数据
            }
            break;

        case 0x17U:
            if (md_request.data_len >= 9U)
            {
                md_request.read_address = ((uint16_t)md_jiexi[2] << 8U) | md_jiexi[3];
                md_request.read_quantity = ((uint16_t)md_jiexi[4] << 8U) | md_jiexi[5];
                md_request.write_address = ((uint16_t)md_jiexi[6] << 8U) | md_jiexi[7];
                md_request.write_quantity = ((uint16_t)md_jiexi[8] << 8U) | md_jiexi[9];
                md_request.byte_count = md_jiexi[10];
                md_request.data = &md_jiexi[11];
                md_request.data_len = md_jiexi_len - 13U;//只保留真正的批量写入数据
            }
            break;

        default:
            break;//未知或赛时新增功能码保留功能码和原始数据区
    }

    return 1U;
}
//组装函数
/*示例：
uint8_t content[5] = {0x04U, 0x41U, 0xA0U, 0x00U, 0x00U};md_Reply(0x04U, content, 5U);
md_reply[0] = 01       从机地址
md_reply[1] = 04       功能码
md_reply[2] = 04       数据字节数
md_reply[3] = 41       float数据
md_reply[4] = A0
md_reply[5] = 00
md_reply[6] = 00
md_reply[7] = CRC低
md_reply[8] = CRC高

md_reply_len = 9
*/
void md_Reply(uint8_t function, const uint8_t *content, uint16_t content_len) //功能码+内容+内容长度
{
    uint16_t i;
    uint16_t crc;

    md_reply_len = 0U;

    if (md_address == 0U || md_address > 247U)
    {
        return;
    }

    if (content_len > (MD_REPLY_SIZE - 4U))
    {
        return;
    }

    if (content == 0 && content_len != 0U)
    {
        return;
    }

    md_reply[0] = md_address;
    md_reply[1] = function;

    for (i = 0U; i < content_len; i++)
    {
        md_reply[2U + i] = content[i];
    }

    md_reply_len = 2U + content_len;
    crc = md_crc(md_reply, md_reply_len);

    md_reply[md_reply_len++] = (uint8_t)(crc & 0x00FFU); //CRC低字节
    md_reply[md_reply_len++] = (uint8_t)(crc >> 8U); //CRC高字节
}
//上报函数 通过RS485发送md_reply中的完整二进制报文
void md_reply_back(void) 
{
    if (md_reply_len < 4U || md_reply_len > MD_REPLY_SIZE) //最短帧为地址、功能码和两字节CRC
    {
        return;
    }

    (void)RS485_SendBytes(md_reply, md_reply_len);
    md_reply_len = 0U; //本次回复发送完成
    md_content_len = 0U; //本次回复内容使用完成
}

//发送内容函数的组装
void md_content_start(void) //开始组装新的Modbus回复内容
{
    md_content_len = 0U;
}
//编码数据并追加到md_content
void md_Content(uint8_t type, const void *data, uint16_t count)
{
    const uint8_t *source;
    uint32_t needed;
    uint32_t value32;
    uint16_t value16;
    uint16_t start;
    uint16_t i;

    if (count == 0U) //没有数据需要追加
    {
        return;
    }

    if (data == 0) //数据地址无效
    {
        md_content_len = MD_CONTENT_SIZE + 1U;
        return;
    }

    switch (type) //计算本次追加后占用的字节数
    {
        case MD_CONTENT_RAW:
        case MD_CONTENT_U8:
            needed = count;
            break;

        case MD_CONTENT_U16:
            needed = (uint32_t)count * 2U;
            break;

        case MD_CONTENT_U32:
        case MD_CONTENT_S32:
        case MD_CONTENT_FLOAT:
            needed = (uint32_t)count * 4U;
            break;

        case MD_CONTENT_BITS:
            needed = ((uint32_t)count + 7U) / 8U;
            break;

        default:
            md_content_len = MD_CONTENT_SIZE + 1U;
            return;
    }

    if (md_content_len > MD_CONTENT_SIZE || needed > (MD_CONTENT_SIZE - md_content_len)) //防止数组越界
    {
        md_content_len = MD_CONTENT_SIZE + 1U;
        return;
    }

    source = (const uint8_t *)data;
    start = md_content_len;

    switch (type)
    {
        case MD_CONTENT_RAW:
        case MD_CONTENT_U8:
            for (i = 0U; i < count; i++)
            {
                md_content[start + i] = source[i];
            }
            break;

        case MD_CONTENT_U16:
            for (i = 0U; i < count; i++)
            {
                memcpy(&value16, &source[(uint32_t)i * 2U], sizeof(value16));
                md_content[start + (uint16_t)(i * 2U)] = (uint8_t)(value16 >> 8U);
                md_content[start + (uint16_t)(i * 2U) + 1U] = (uint8_t)value16;
            }
            break;

        case MD_CONTENT_U32:
        case MD_CONTENT_S32:
        case MD_CONTENT_FLOAT:
            for (i = 0U; i < count; i++)
            {
                memcpy(&value32, &source[(uint32_t)i * 4U], sizeof(value32));
                md_content[start + (uint16_t)(i * 4U)] = (uint8_t)(value32 >> 24U);
                md_content[start + (uint16_t)(i * 4U) + 1U] = (uint8_t)(value32 >> 16U);
                md_content[start + (uint16_t)(i * 4U) + 2U] = (uint8_t)(value32 >> 8U);
                md_content[start + (uint16_t)(i * 4U) + 3U] = (uint8_t)value32;
            }
            break;

        case MD_CONTENT_BITS:
            for (i = 0U; i < needed; i++)
            {
                md_content[start + i] = 0U;
            }

            for (i = 0U; i < count; i++)
            {
                if (source[i] != 0U)
                {
                    md_content[start + (i / 8U)] |= (uint8_t)(1U << (i % 8U));
                }
            }
            break;

        default:
            md_content_len = MD_CONTENT_SIZE + 1U;
            return;
    }

    md_content_len = (uint16_t)(start + needed);
}

//计算CRC-16/MODBUS校验值
uint16_t md_crc(const uint8_t *data, uint16_t length) 
{
    uint16_t crc = 0xFFFFU;
    uint16_t i;
    uint8_t bit;

    for (i = 0U; i < length; i++)
    {
        crc ^= data[i];

        for (bit = 0U; bit < 8U; bit++)
        {
            if ((crc & 0x0001U) != 0U)
            {
                crc = (crc >> 1U) ^ 0xA001U;
            }
            else
            {
                crc >>= 1U;
            }
        }
    }

    return crc;
}

//四类数据组中的数据转换器
/*float voltage = 20.0f; md_exchange(MD_AREA_INPUT, 2U, MD_EXCHANGE_FLOAT, &voltage, 1U);
在MD_WORD_AB_CD字序下，结果为：md_input_registers[2] = 0x41A0 ； md_input_registers[3] = 0x0000*/
void md_exchange(uint8_t area, uint16_t address, uint8_t type, const void *data, uint16_t count) //转换数据并写入指定Modbus数据区
{
    uint16_t *register_array = 0; //保存目标寄存器数组地址
    uint8_t *bit_array = 0; //保存目标位数组地址
    uint16_t area_count = 0U; //目标数据区的总容量
    uint16_t register_step = 0U; //每个数据占用的寄存器数量
    uint16_t i;
    uint32_t value32;
    uint16_t high_word;
    uint16_t low_word;
    const uint8_t *source = (const uint8_t *)data; //把任意类型的数据地址统一看作字节地址

    if (data == 0 || count == 0U) //没有有效数据时不执行转换
    {
        return;
    }

    switch (area) //选择需要写入的Modbus数据区
    {
        case MD_AREA_INPUT:
            register_array = md_input_registers;
            area_count = MD_INPUT_COUNT;
            break;

        case MD_AREA_HOLDING:
            register_array = md_holding_registers;
            area_count = MD_HOLDING_COUNT;
            break;

        case MD_AREA_COIL:
            bit_array = md_coils;
            area_count = MD_COIL_COUNT;
            break;

        case MD_AREA_DISCRETE:
            bit_array = md_discrete_inputs;
            area_count = MD_DISCRETE_COUNT;
            break;

        default:
            return; //数据区编号错误
    }

    if (type == MD_EXCHANGE_BITS) //处理线圈和离散输入数据
    {
        if (bit_array == 0 || address >= area_count || count > (area_count - address))
        {
            return; //目标不是位数据区或写入范围越界
        }

        for (i = 0U; i < count; i++)
        {
            bit_array[address + i] = source[i] != 0U ? 1U : 0U;
        }

        return;
    }

    if (register_array == 0) //普通数据不能写入线圈或离散输入区
    {
        return;
    }

    switch (type) //确定每个数据占用几个16位寄存器
    {
        case MD_EXCHANGE_U8:
        case MD_EXCHANGE_U16:
            register_step = 1U;
            break;

        case MD_EXCHANGE_U32:
        case MD_EXCHANGE_S32:
        case MD_EXCHANGE_FLOAT:
            register_step = 2U;
            break;

        default:
            return; //不支持的数据类型
    }

    if (address >= area_count || count > ((area_count - address) / register_step))
    {
        return; //写入地址或数据数量超出数组范围
    }

    switch (type) //按照数据类型执行转换
    {
        case MD_EXCHANGE_U8:
            for (i = 0U; i < count; i++)
            {
                register_array[address + i] = source[i];
            }
            break;

        case MD_EXCHANGE_U16:
            for (i = 0U; i < count; i++)
            {
                memcpy(&register_array[address + i], &source[(uint32_t)i * 2U], sizeof(uint16_t));
            }
            break;

        case MD_EXCHANGE_U32:
        case MD_EXCHANGE_S32:
        case MD_EXCHANGE_FLOAT:
            for (i = 0U; i < count; i++)
            {
                memcpy(&value32, &source[(uint32_t)i * 4U], sizeof(uint32_t));

                high_word = (uint16_t)(value32 >> 16U);
                low_word = (uint16_t)value32;

                if (APP_MD_WORD_ORDER == MD_WORD_AB_CD)
                {
                    register_array[address + i * 2U] = high_word;
                    register_array[address + i * 2U + 1U] = low_word;
                }
                else
                {
                    register_array[address + i * 2U] = low_word;
                    register_array[address + i * 2U + 1U] = high_word;
                }
            }
            break;

        default:
            break;
    }
}

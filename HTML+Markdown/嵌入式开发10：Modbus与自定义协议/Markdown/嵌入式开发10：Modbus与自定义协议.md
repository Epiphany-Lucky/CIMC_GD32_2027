# 嵌入式开发10：Modbus、Send_Ask 与 ASCLL 协议

## 主线位置

UART/RS485 负责把电信号变成字节，协议层负责给字节安排身份、边界和含义。本课将 081501 中的三类协议放入同一套解释框架：Modbus RTU、Send_Ask 自定义十六进制文本协议，以及 ASCLL 的 command: 明文协议。

## 从零理解：协议就是给字节安排“身份、边界和含义”

单独的字节没有业务含义，只有放进协议规定的帧结构后，才可能被解释成设备地址、命令、数据、校验或结束标志。协议的本质，是让发送方和接收方对同一串字节拥有相同的解释规则。

可以把 RS485 想成一条传送带，所有数据都从同一条传送带到达。Modbus 包裹按“地址—功能—数据—校验”贴标签；Send_Ask 包裹以 A5 B6 开头、B6 A5 结尾，内容用十六进制字符表示；ASCLL 包裹则在外面写着 command:，内容是人能读的文字。前台必须按规则逐个识别，确认属于哪一类后，才能交给对应业务部门。

协议处理可以分成五层：

1. **物理传输层**：USART1、RS485 收发器和方向脚把电信号变成字节。
2. **接收缓存层**：DMA/中断把字节保存到 RS485_Buffer，用 RS485_Len 和 RS485_Flag 表示一帧暂时收完。
3. **协议识别层**：End_Task() 判断这批数据像 Modbus、Send_Ask 还是 ASCLL。
4. **协议解析层**：检查帧头、长度、地址、版本、CRC，并把原始字节整理成结构体。
5. **业务应用层**：读取 ADC、修改 DAC、保存 Flash、更新报警或组装回复。

三类协议必须由同一个入口管理，因为它们共享同一条 RS485 链路和同一组接收变量。如果每个协议都独立读取 RS485_Buffer，就可能出现两个任务同时消费一帧、前一个协议清零标志而后一个协议读不到数据，或者错误报文被重复回复。

CRC 正确也不代表请求一定有效。CRC 只能说明这批字节满足校验算法，还要继续检查设备地址、功能码、版本、参数范围和当前业务状态。

## 1. 从 RS485 接收区进入协议入口

参考工程使用 USART1 连接 RS485，PA1 控制方向。协议解析消费的是串口驱动已经整理好的接收片段，而不是直接读取 UART 数据寄存器：

~~~text
USART1 → DMA/中断 → RS485_Buffer
                         ↓
                  RS485_Len / RS485_Flag
                         ↓
                       End_Task()
~~~

教学模型如下：

~~~c
void End_Task(void)
{
    if (RS485_Flag == 0U) return;

    if (MD_Task() == 0U)
    {
        if (bw_jie_xi() == 0U)
        {
            if (ac_jie_xi() == 0U)
            {
                RS485_Printf("none\r\n");
                RS485_Flag = 0U;
                RS485_Len = 0U;
            }
        }
    }

    BW_Task();
    AC_Task();
}
~~~

md_jie_xi()、bw_jie_xi()、ac_jie_xi() 负责识别和整理请求；APP_Modbus.c、APP_Task.c 和 APP_Ascll.c 再根据状态执行具体业务。协议层不应该直接承担所有 ADC、Flash 或 DAC 细节。

## 2. 统一分发顺序

工程的统一分发顺序是：

~~~text
先判断 Modbus
    ↓ 不是 Modbus
再判断 A5B6 自定义协议
    ↓ 不是自定义协议
再判断 command: 明文协议
    ↓ 都不是
普通未知内容或疑似错误帧处理
~~~

确认属于某个协议后，该协议才取得接收区所有权，并负责适时清除 RS485_Flag 和 RS485_Len。其他设备的合法报文需要静默忽略；疑似 Modbus 错帧也不能随意当成普通字符串回复 none。

## 3. Modbus RTU 帧结构

常见 Modbus RTU 帧由从机地址、功能码、数据区和 CRC 组成，帧之间通过字符时间间隔区分：

~~~text
从机地址 → 功能码 → 数据区 → CRC 低字节 → CRC 高字节
~~~

MD_Request_t 保存解析后的请求：

~~~c
typedef struct
{
    uint8_t address;
    uint8_t function;
    uint16_t read_address;
    uint16_t read_quantity;
    uint16_t write_address;
    uint16_t write_quantity;
    uint16_t value;
    uint8_t byte_count;
    const uint8_t *data;
    uint16_t data_len;
} MD_Request_t;
~~~

md_jie_xi() 负责识别并保存二进制或十六进制文本形式的 Modbus RTU 请求；md_is_rtu_candidate() 用于判断一段数据是否像 Modbus，帮助工程对疑似错误帧保持静默；md_crc() 计算 CRC-16/MODBUS。要特别记住：Modbus RTU 在线路上通常低字节在前、高字节在后。

## 4. Modbus 数据区、功能码与异常

工程维护四类数据区：

- md_coils：线圈区，通常保存可读写的 0/1 状态；
- md_discrete_inputs：离散输入区，通常保存只读状态；
- md_holding_registers：保持寄存器区，用于参数和控制值；
- md_input_registers：输入寄存器区，用于采样值、时间和设备状态。

支持的典型功能码包括：

~~~text
01 读取线圈
02 读取离散输入
03 读取保持寄存器
04 读取输入寄存器
05 写单个线圈
06 写单个保持寄存器
0F 写多个线圈
10 写多个保持寄存器
11 报告从机标识
17 读写多个保持寄存器
~~~

协议数据不能直接把 C 语言变量的内存布局当作对方协议。md_exchange() 根据 MD_EXCHANGE_U8、MD_EXCHANGE_U16、MD_EXCHANGE_U32、MD_EXCHANGE_S32、MD_EXCHANGE_FLOAT 和 MD_EXCHANGE_BITS 将业务数据转换到指定区域；md_Content() 则把内容编码到回复缓冲区。

当功能码不支持、地址越界、请求数量非法或设备暂时忙时，工程使用 MD_Exception() 组装标准异常回复，把原功能码加上异常标志，再放入异常码，而不是随意发送一段字符串。

## 5. Modbus 与应用层

APP_Modbus_Init() 初始化 Modbus 从机地址、四类数据区和业务默认值；md_ji_cun_qi_maker() 周期刷新实时测量值、变比、阈值、报警、RTC、DAC、版本和设备状态，再把它们写入输入寄存器或保持寄存器。

典型调用链是：

~~~text
RS485 收到 Modbus 请求
    → MD_Task()/md_jie_xi()
    → 填写 MD_Request_t
    → APP_Modbus.c 判断功能码和地址
    → md_exchange()/md_Content()
    → md_Reply()
    → md_reply_back()
    → USART1_DMA_Send()
~~~

这样协议层负责寄存器格式，应用层负责把寄存器地址与 ADC、报警、DAC、Flash 等真实业务建立映射。

## 6. Send_Ask 自定义十六进制文本帧

这套协议在 RS485 上发送可打印的十六进制字符，但字符背后代表二进制帧。完整二进制格式为：

~~~text
A5 B6
设备ID 2字节
类型 1字节
命令字 2字节
内容长度 1字节
版本 1字节
内容区
CRC 高字节
CRC 低字节
B6 A5
~~~

BW_Frame_t 保存设备 ID、帧类型、命令字、内容长度、版本和内容。BW_TYPE_COMMAND 表示命令，BW_TYPE_ACK 表示正常应答，BW_TYPE_HEARTBEAT 表示心跳或广播寻找，BW_TYPE_ERROR 表示错误回复。

接收解析顺序是：

1. 确认接收数据是偶数个合法十六进制字符；
2. 将两个字符还原为一个二进制字节；
3. 检查 A5 B6 帧头和 B6 A5 帧尾；
4. 检查设备 ID、广播 ID、内容长度和 BW_VERSION；
5. 计算 CRC，与帧内 CRC 比较；
6. 将字段写入 bw_request，设置 BW_STATE_REQUEST。

自定义协议也使用 CRC-16/MODBUS 的计算多项式，但最终发送顺序是高字节、低字节，不能直接照搬 Modbus RTU 的 CRC 字节排列。这是两个协议最容易混淆的地方之一。

## 7. 自定义协议状态机和回复

bw_state 的状态含义是：

- BW_STATE_IDLE：空闲，可以接收新帧；
- BW_STATE_RECEIVE：已保存十六进制文本，等待转换解析；
- BW_STATE_REQUEST：请求已解析，等待应用层处理；
- BW_STATE_REPLY：应用层已经填写回复，等待底层组帧；
- BW_STATE_SEND：完整十六进制文本已经生成，等待 RS485 发送。

应用组装回复时使用：

~~~c
bw_content_start();
bw_Content(BW_CONTENT_FLOAT, &value, 1U);
(void)bw_Reply(device_id, BW_TYPE_ACK, command,
              bw_content, (uint8_t)bw_content_len);
~~~

无额外内容的成功回复可以调用 bw_Ok()，统一错误回复可以调用 bw_Error()。bw_reply_back() 最终把二进制帧转换为十六进制文本，再通过 RS485_Printf() 发出。

## 8. 自定义协议应用层

APP_Task.c 处理已经解析完成的自定义请求，包括：

- 查询设备 ID、版本、实时采样值和通道数据；
- 设置变比、报警阈值和 DAC 输出；
- 设置自动上报周期、报警模式和波特率；
- 读取、清除报警记录；
- 请求休眠、复位和升级；
- 将变比、阈值、DAC 和通信配置保存到 SPI Flash。

协议层只负责把命令字和内容交给应用层，应用层再决定是否允许、是否需要保存、是否要延迟到回复发送完成后执行。BW_Task() 由调度器周期运行，维护心跳、自动上报、报警记录和 pending 动作。

## 9. ASCLL 的 command: 明文协议

ASCLL 协议适合串口助手和人工调试，格式大致为：

~~~text
command:命令名称=参数\r\n
command:命令名称:参数\r\n
~~~

例如：

~~~text
command:get_data\r\n
command:set_dac=2048\r\n
command:set_ratio=ch0=2.0,ch1=3.0\r\n
~~~

ac_jie_xi() 首先检查 command: 前缀，去掉末尾 CRLF，再确认内容全部是可打印 ASCII，最后将命令名称和参数保存到 AC_Request_t。参数分隔符可以是 = 或 :，没有参数时 has_content 为 0。

回复由 ac_Content() 逐项拼接内容，ac_Reply() 自动添加 report: 和 CRLF，ac_reply_back() 再调用 RS485_Printf() 发送完整字符串。明文协议虽然容易观察，也必须检查命令长度、参数范围、命令名称和非法字符。

## 10. 明文协议应用层

AC_Task() 处理已经解析好的明文请求，工程中可以查询或设置：

- 设备信息、版本、设备 ID、时间和波特率；
- 六路实时数据、指定通道、变比和报警阈值；
- 自动采样、采样周期、报告周期和 DAC；
- 报警状态、报警记录和日志记录；
- 工厂复位、休眠、升级和回滚请求。

常见的应用边界是：ac_jie_xi() 负责拆分字符串，AC_Task() 负责解释命令并执行业务，ac_Reply() 负责生成统一回复，Flash、RTC、ADC、DAC 等底层能力仍由各自驱动和功能模块提供。

## 11. 三类协议共享同一套业务数据

协议不同，不代表设备内部要维护三份互相矛盾的数据。工程使用统一的业务变量保存实时通道、变比、阈值、报警、DAC 和配置状态，再由不同协议完成格式映射：

~~~text
UART 接收字节
    → End_Task 判断协议
    → Modbus：映射到寄存器
    → Send_Ask：映射到命令字和内容区
    → ASCLL：映射到命令字符串和 report
    → APP_Task 执行统一业务
    → ADC / DAC / OLED / Flash / RS485
~~~

如果三类协议各自直接操作硬件，就会产生重复代码和不一致，例如同一个通道在三处使用不同的变比，或者某条协议修改的参数没有同步到 Flash。更稳妥的做法是：协议层负责翻译请求，应用层负责统一动作，底层驱动负责真正操作硬件。

## 12. 调试与实验验收

### 常见问题

- Modbus 无回复：检查从机地址、功能码、CRC 字节顺序、T3.5、方向脚和接收标志。
- 自定义帧错误：检查 A5 B6、B6 A5、十六进制字符数量、设备 ID、版本、长度和 CRC 高低字节。
- 明文无响应：检查 command:、CRLF、命令名称、参数分隔符和字符串长度。
- 偶尔丢帧：检查接收区是否被重复消费、协议任务是否被 Flash 阻塞、缓冲区是否覆盖。
- 回复后设备异常：检查复位、波特率切换、休眠和升级是否延迟到回复发送完成之后。

### 综合实验

1. 通过 Modbus 读取一个输入寄存器中的采样值。
2. 通过 Send_Ask 自定义命令读取同一通道，并验证 CRC 和内容长度。
3. 通过 command:get_data 获取明文结果。
4. 比较三种协议的帧边界、编码、回复格式和错误处理。
5. 设置 DAC 或报警阈值，确认 OLED、LED、Flash 和后续读取结果一致。
6. 构造错误 CRC、错误设备 ID、未知功能码和未知字符串，记录每种输入的处理结果。

## 本课完成标准

能够画出 RS485 接收区到 End_Task() 的数据链，区分 Modbus、Send_Ask 和 ASCLL 的帧结构与校验方式，并说明协议解析、业务处理、RS485 回复以及 Flash/ADC/OLED 应用之间的边界。

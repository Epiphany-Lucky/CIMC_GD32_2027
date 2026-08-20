# 串口0硬件初始化实现前设计

## 文档定位

- 类型：实现前设计
- 来源需求：先完成串口0初始化，暂不实现 DMA 内容，按硬件层与 APP 层分层。
- 关联工程：`D:/desktop/2027年CIMC培训/CIMC_GD32_Epiphany/01_Software/V1/APP_V1`
- 关联原始工程：`D:/desktop/2027年CIMC培训/081501/APP`
- 复杂度：中
- 状态：已实施
- 最后更新：2026-08-19

## 一、当前理解

本次只增加 USART0 的底层初始化，使系统上电后完成 GPIOA PA9/PA10 复用和 USART0 外设配置。当前阶段不实现 DMA 接收、接收中断、接收缓存、发送封装、协议解析和 `APP_UART.c/.h` 用户运行逻辑。

## 二、复杂度判定（G1）

| 硬条件 | 命中 | 依据 |
|--------|------|------|
| H1 涉及文件 ≥5 | 是 | 计划涉及 `HardWare/USART/USART.c`、`USART.h`、`HeaderFiles/HeaderFiles.h`、`Function/Function.c`、`.eide/eide.yml`、`Epiphany_GD32_CIMC.uvprojx`，共 6 个文件。 |
| H2 改数据库结构 | 否 | 本次不涉及数据库。 |
| H3 新增/改对外接口 | 否 | 仅新增本工程内部硬件初始化入口 `USART0_Init()`，不涉及网络 endpoint 或协议契约。 |
| H4 涉及权限/鉴权 | 否 | 不涉及权限。 |
| H5 涉及资金/订单/库存 | 否 | 不涉及业务数据。 |
| H6 改公共模块 | 否 | 当前串口硬件模块尚未存在；不修改已被至少三处复用的公共工具。 |
| H7 引入新依赖 | 否 | 复用现有 GD32F4xx 标准外设库，不增加第三方库。 |
| H8 跨端协同 | 否 | 只改嵌入式工程内部文件。 |
| H9 改构建/部署/CI/环境配置 | 是 | 新增源文件必须登记到 `.eide/eide.yml` 和 Keil `.uvprojx`，并补充 `HardWare/USART` 头文件搜索路径。 |
| H10 存在业务口径不明 | 否 | `081501` 已给出串口0引脚、AF7 和 8N1 配置；原工程 `Function.c` 明确以 115200 初始化。 |

- 命中条数：2（H1、H9）。
- 判定结果：中等，需完成 G2 设计并经用户确认后实现。
- 用户确认降级：否。

## 三、现状调查结论

| 调查项 | 结论 | 依据 |
|--------|------|------|
| 当前串口 APP 文件 | `APP_UART.c/.h` 存在但为空，本次不在其中写用户运行逻辑。 | `../Function/APP_UART.c`、`../Function/APP_UART.h` 文件长度均为 0。 |
| 当前系统初始化 | `System_Init()` 已依次初始化 SysTick、LED、KEY 和 APP_KEY，尚未调用串口初始化。 | `../Function/Function.c:19-27`。 |
| 当前公共头文件 | `HeaderFiles.h` 当前包含 `Function.h`、`LED.h`、`KEY.h`，尚未包含 USART 硬件头文件。 | `../HeaderFiles/HeaderFiles.h:14-16`。 |
| 当前工程登记 | EIDE 的 HardWare 文件组只有 LED.c、KEY.c；Keil 的 HardWare 组同样只有 LED.c、KEY.c。 | `.eide/eide.yml:17-21`、`Epiphany_GD32_CIMC.uvprojx:404-417`。 |
| 原始串口0引脚 | PA9 为 TX、PA10 为 RX，AF7。 | `D:/desktop/2027年CIMC培训/081501/APP/Driver/USART/USART.c:3,39-47`。 |
| 原始串口0格式 | 8 位数据、无校验、1 位停止位、收发使能；原始代码后续还启用了 DMA 和空闲中断，本次明确截断在 DMA 之前。 | `D:/desktop/2027年CIMC培训/081501/APP/Driver/USART/USART.c:49-63`。 |
| 原始初始化调用 | 原工程系统初始化调用 `USART0_Init(115200U)`。 | `D:/desktop/2027年CIMC培训/081501/APP/Function/Function.c:24-31`。 |
| 已有串口业务实现 | 在 `APP_V1` 的 `Function/HardWare/User/HeaderFiles` 中搜索 `USART0_Init|UART0|串口0`，除 GD32 库寄存器定义外未找到可复用的串口0初始化模块；`APP_UART.c/.h` 为空。 | `rg -n -i "USART0_Init|UART0|串口0" ..\Function ..\HardWare ..\User ..\HeaderFiles -g '*.c' -g '*.h'`。 |

## 四、能力地图核对（G2）

| 能力类型 | 是否已有可复用能力 | 复用入口 | 本次处理 | 若新增，为何不能复用 |
|----------|---------------------|----------|----------|---------------------|
| 硬件 GPIO/外设初始化分层 | 是 | `../HardWare/LED/LED.c/.h`、`../HardWare/KEY/KEY.c/.h` | 复用目录和命名约定 | 不适用。 |
| GD32 USART 标准外设 API | 是 | `../Library/GD32F4xx_standard_peripheral/Include/gd32f4xx_usart.h`、`Source/gd32f4xx_usart.c` | 复用 | 不适用。 |
| 系统初始化入口 | 是 | `../Function/Function.c:System_Init()` | 扩展，增加一次 `USART0_Init(115200U)` 调用 | 不适用。 |
| 串口0硬件初始化模块 | 否 | 当前 `rg` 未找到模块实现，`APP_UART.c/.h` 为空 | 新增 `../HardWare/USART/USART.c/.h` | 当前没有可复用的工程级串口0硬件封装；直接复用 081501 会把 DMA、中断和业务缓存一并带入，超出本次范围。 |
| APP 串口用户逻辑 | 否 | `../Function/APP_UART.c/.h` 为空 | 不涉及，保留为空 | 本阶段尚未实现收发和协议需求。 |
| 文档 | 是 | 现有 `D:/desktop/2027年CIMC培训/HTML+Markdown` 课件结构 | 本阶段只记录治理和归档；串口课件待底层和 APP 分阶段完成后同步 | 不适用。 |

## 五、设计方案

### 5.1 推荐方案

新增 `HardWare/USART` 硬件模块：

1. `USART.h` 只暴露串口0初始化入口和引脚/格式宏。
2. `USART.c` 开启 `RCU_GPIOA`、`RCU_USART0`，将 PA9/PA10 配置为 AF7，设置 GPIO 复用输入输出属性。
3. 对 USART0 执行复位、波特率设置、8N1 配置、关闭 RTS/CTS、开启收发和 USART0。
4. `System_Init()` 在 SysTick 后调用 `USART0_Init(115200U)`。
5. 同步更新 HeaderFiles、EIDE 和 Keil 工程登记，确保两种构建入口都能找到新增源文件。

### 5.2 不采用的方案

| 方案 | 核心做法 | 不采用原因 |
|------|----------|------------|
| 直接移植 081501 的 USART.c | 一次性复制 DMA、空闲中断、缓存和 USART0 初始化 | 会把 DMA 与接收业务带入当前阶段，违反用户要求的逐步实现边界。 |
| 把初始化写入 `APP_UART.c` | 在 APP 层直接开启 GPIO 和 USART 外设 | 违反项目“HardWare 只放硬件初始化、Function/APP_* 放用户运行逻辑”的分层约定。 |
| 在 `main.c` 中直接写寄存器配置 | 省略硬件模块文件 | 破坏现有 `System_Init()` 统一初始化入口，后续 DMA/APP 扩展难以复用。 |

### 5.3 复用与新增边界

- 本次复用：GD32F4xx 标准外设库、现有 `HardWare` 目录分层、`System_Init()` 初始化入口、现有工程的 AC5 编译配置。
- 本次扩展：`HeaderFiles.h`、EIDE 和 Keil 工程登记；`System_Init()` 增加 USART0 初始化调用。
- 本次新增：`HardWare/USART/USART.h`、`HardWare/USART/USART.c`。
- **明确不做：** 不启用 DMA；不配置 USART0 中断；不编写 IRQ Handler；不创建接收缓存、帧解析、printf 封装或 APP_UART 业务函数；不修改 USART1/RS485。

## 六、影响范围

| 范围 | 是否影响 | 具体对象与说明 |
|------|----------|----------------|
| 前端页面 | 否 | 不涉及。 |
| 后端接口 | 否 | 不涉及。 |
| 数据库 | 否 | 不涉及。 |
| 权限 | 否 | 不涉及。 |
| 脚本 / 配置 | 是 | `.eide/eide.yml` 和 `Epiphany_GD32_CIMC.uvprojx` 增加 USART 源文件与头文件搜索路径。 |
| 项目文档 | 是 | 本治理设计和任务归档；串口课件暂不扩展到 DMA/APP 内容。 |
| API 文档 | 否 | 本阶段不对外发布通信协议 API。 |
| 流程文档 | 否 | 不涉及流程变更。 |

## 七、风险与回滚

| 风险 | 触发条件 | 影响 | 缓解措施 |
|------|----------|------|----------|
| 实际板卡串口引脚与 081501 不一致 | PA9/PA10 未连接到当前 USB-TTL 或板载接口 | 无法观察串口信号 | 先按 081501 原始证据实现，烧录后用示波器或串口工具验证 PA9 TX；若板卡原理图不同，再单独调整映射。 |
| 波特率与上位机不一致 | 上位机不是 115200 | 串口乱码 | 初始化接口保留 `baudrate` 参数，当前系统调用沿用原工程 115200。 |
| 工程只登记一个构建入口 | 只改 EIDE 或只改 Keil | 另一构建入口缺少 USART.c | 同时更新 `.eide/eide.yml` 和 `.uvprojx`，并执行当前构建验证。 |
| 后续误把初始化当成完整串口功能 | APP 层直接依赖未实现收发接口 | 后续接口边界混乱 | 本阶段只提供初始化入口，DMA、接收、发送和协议单独立项。 |

- 回滚方案：删除新增 `HardWare/USART/USART.c/.h`，撤销 `HeaderFiles.h`、`Function.c`、`.eide/eide.yml` 和 `.uvprojx` 中对应登记/调用即可；不触碰现有 LED、KEY 和 APP_KEY 文件。

## 八、验收标准（G3 计划）

| 验收项 | 验证命令 / 操作 | 期望结果 | 实际结果 | 状态 |
|--------|----------------|----------|----------|------|
| 硬件初始化代码 | 静态检查 `USART0_Init()` | 仅包含 GPIOA PA9/PA10、AF7、USART0 时钟和 8N1 配置 | `USART.c:3-30` 已完成 | ✅ |
| DMA 边界 | 搜索 `USART0_Init` 所在新增文件中的 `dma_`、`DMA_`、`USART_INT`、`IRQHandler` | 0 命中 | `rg` 检查新增 USART 文件为 0 命中 | ✅ |
| 工程登记 | 检查 `.eide/eide.yml` 和 `.uvprojx` | USART.c 已加入 HardWare 组，USART 目录已加入头文件搜索路径 | EIDE: `eide.yml:17-21,107`；Keil: `uvprojx:343,404-421` | ✅ |
| 构建 | 执行 EIDE `--rebuild --no-color` | 0 Error、0 Warning | exit 0，构建成功；`Code=3568 RO-data=460 RW-data=56 ZI-data=1160` | ✅ |
| 上电引脚 | 烧录后 PA9 接串口工具/示波器 | 初始化后串口外设保持使能，后续发送阶段再验证波形 | 待硬件验证 | ⬜ |

## 九、实现前结论

- [x] 已完成 G1 复杂度判定。
- [x] 已完成工程现状调查和能力地图核对。
- [x] 已形成仅包含 USART0 初始化的分阶段方案。
- [x] 用户已确认进入实现：“开始吧”。
- [x] 已完成 USART0 初始化实现和 G3 验收。

## 十、实现完成与 G3 结果

- 实现文件：`../HardWare/USART/USART.c`、`USART.h`。
- 初始化调用：`../Function/Function.c:24` 调用 `USART0_Init(USART0_BAUDRATE_DEFAULT)`，默认值为 115200。
- 硬件配置：GPIOA PA9/PA10、AF7、内部上拉、推挽、50 MHz；USART0 配置为 8N1，关闭 RTS/CTS，开启收发。
- DMA 边界：本次没有 DMA、USART0 中断、接收缓存和 IRQ Handler。
- 工程登记：已同步 `.eide/eide.yml` 和 `Epiphany_GD32_CIMC.uvprojx`。
- 构建结果：EIDE AC5 完整重构建 exit 0，构建成功；程序大小 `Code=3568 RO-data=460 RW-data=56 ZI-data=1160`。
- 未完成项：尚未接入发送/接收接口、DMA、APP_UART 业务和目标板实测。

## 十一、USART0 轮询收发扩展设计

### 11.1 范围确认与 G1

- 用户确认依据：在上一阶段已说明“下一步可以继续实现串口0的轮询发送/接收，再单独加入 DMA”，用户回复“继续吧”。本轮据此进入轮询收发实现。
- 涉及文件：`../HardWare/USART/USART.h`、`USART.c`、本设计文档、`.ai-governance/capability-map.md`、任务归档，共 5 个任务文件，命中 H1。
- H2/H4/H5/H7/H8/H9/H10：未命中；不涉及数据库、权限、资金、新依赖、跨端协同、构建配置或未确认业务规则。
- 判定结果：中等；复用现有 USART0 模块和 GD32 标准库，不新增 APP 业务层。

### 11.2 G2 能力复用与接口设计

- 复用：`USART0_Init()`、USART0 PA9/PA10/AF7 配置、GD32 `usart_data_transmit()`、`usart_data_receive()` 和状态标志读取接口。
- 扩展接口：
  - `USART0_SendByte(uint8_t data)`：轮询等待 TBE，发送一个字节。
  - `USART0_SendString(const char *string)`：逐字节调用发送接口，遇到 `\\0` 结束。
  - `USART0_ReadByte(uint8_t *data)`：非阻塞读取；有数据返回 1 并写入 `data`，无数据返回 0。
- 新增理由：当前 USART 硬件层只有初始化入口；`APP_UART.c/.h` 为空，且本轮不引入用户业务需求，因此收发原语继续归属硬件底层。
- 明确不做：不使用 DMA；不启用 USART0 接收中断；不创建缓存、帧协议、printf 重定向、阻塞式整帧接收和 APP_UART 任务。

### 11.3 风险与验收

- 发送函数是短时轮询，会等待发送数据寄存器空；不在发送函数中等待整帧 TC，后续若切换 RS485 或低功耗场景需单独增加发送完成接口。
- `USART0_ReadByte()` 是非阻塞接口，调用方必须自行决定轮询频率和数据缓存策略；本轮不改调度器。
- 验收：静态检查三个接口；确认新增代码不包含 DMA/中断关键词；EIDE AC5 完整构建为 0 Error/0 Warning；APP_UART 和 Function.c 不增加业务逻辑。

### 11.4 实现与 G3 结果

- `../HardWare/USART/USART.h:18-20` 已增加 `USART0_SendByte()`、`USART0_SendString()` 和 `USART0_ReadByte()` 三个硬件层接口。
- `../HardWare/USART/USART.c:33-68` 已实现轮询发送和非阻塞轮询接收；空指针输入直接返回，不引入缓存或阻塞式整帧接收。
- 静态检查：新增代码未命中 `dma_`、`DMA_`、`USART_INT`、`IRQHandler`；`APP_UART.c/.h` 和调度器未增加业务逻辑。
- 构建验证：EIDE AC5 完整重构建 exit 0，构建成功；`Code=3568 RO-data=460 RW-data=56 ZI-data=1160`，输出未出现编译错误或警告。
- G3 结论：轮询收发底层接口验收通过；尚未进行目标板串口工具实测，DMA、协议和 APP 层仍未实现。

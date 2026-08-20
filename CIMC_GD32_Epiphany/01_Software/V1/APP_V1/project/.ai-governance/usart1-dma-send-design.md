# USART1 TX DMA 与 RS485 发送封装实现前设计

## 文档定位

- 类型：实现前设计
- 来源需求：用户要求在已经完成的 USART1/RS485 初始化基础上，加入 USART1 DMA 和发送封装。
- 关联任务：`usart1-rs485-initialization-design.md`
- 关联工程：`APP_V1`
- 复杂度：大
- 状态：已实施
- 最后更新：2026-08-20

## 一、当前理解

本次在现有 USART1/RS485 初始化基础上，增加 USART1 TX DMA 和用户层发送接口。DMA 发送启动时自动将 PA1 DE 拉高，DMA 数据搬运完成后继续等待 USART1 `TC`，确认最后一位已经发出后再将 PA1 拉低，恢复 RS485 接收状态。

“USART1 DMA”存在 TX DMA、RX DMA 两种含义。结合本次需求同时提出“发送封装”，本设计将本轮 DMA 范围限定为 USART1 TX DMA；USART1 RX DMA、空闲中断、T3.5 定时、环形缓存和协议解析继续单独立项。

## 二、复杂度判定

| 硬条件 | 命中 | 依据 |
|--------|------|------|
| H1 涉及文件 ≥5 | 是 | 预计修改/新增 `HardWare/USART/USART.h`、`USART.c`、`Function/APP_RS485.h`、`APP_RS485.c`、`HeaderFiles/HeaderFiles.h`、`.eide/eide.yml`、`Epiphany_GD32_CIMC.uvprojx`，并新增本设计和任务归档。 |
| H2 改数据库结构 | 否 | 不涉及数据库；项目范围内无数据库脚本。 |
| H3 新增/改对外接口 | 是 | 将新增 USART1 TX DMA 接口和 APP_RS485 发送、忙状态、等待接口。 |
| H4 涉及权限/鉴权 | 否 | 不涉及权限和鉴权。 |
| H5 涉及资金/订单/库存 | 否 | 不涉及业务数据。 |
| H6 改公共模块 | 是 | `USART.h/.c` 是 USART0、USART1 和 APP UART 共用的硬件模块；`HeaderFiles.h` 是工程头文件汇总入口。 |
| H7 引入新依赖 | 否 | 复用现有 GD32 标准外设库、DMA API 和 C 标准库，不新增第三方依赖。 |
| H8 跨端协同 | 否 | 不涉及前端、后端或多服务协同。 |
| H9 改构建/部署/CI | 是 | 新增 `APP_RS485.c` 后需要同步登记 EIDE `.eide/eide.yml` 和 Keil `Epiphany_GD32_CIMC.uvprojx`。 |
| H10 业务口径不明 | 是 | “USART1 DMA”未明确 TX、RX 或双向；发送封装的阻塞/非阻塞语义和 DMA 缓冲区生命周期需要明确。 |

- 命中条数：5
- 判定结果：大
- 是否存在用户确认降级：否
- 降级后跳过的治理项：无
- 降级后剩余风险：无

## 三、现状调查结论

| 调查项 | 结论 | 依据 |
|--------|------|------|
| 当前 USART1 | 已完成 PA2 TX、PA3 RX、PA1 DE、AF7、115200、8N1 初始化，但未配置 USART1 DMA | `../HardWare/USART/USART.c:98-137`、`../HardWare/USART/USART.h:14-34` |
| 当前 USART0 DMA | 已有非阻塞 TX DMA：DMA1 CH7、`DMA_SUBPERI4`，并提供发送/忙状态/等待接口 | `../HardWare/USART/USART.c:3-53,178-250`、`../HardWare/USART/USART.h:40-44` |
| 当前 APP 发送包装 | `APP_UART.c/.h` 只包装 USART0 DMA，不能表达 RS485 DE 自动切换 | `../Function/APP_UART.c:3-29`、`../Function/APP_UART.h:7-10` |
| 原 USART1 DMA | 原 `081501` 工程已使用 DMA0 CH5、`DMA_SUBPERI4` 做 USART1 RX DMA，但没有可直接复用的 USART1 TX DMA 封装 | `D:/desktop/2027年CIMC培训/081501/APP/Driver/USART/USART.c:166-183` |
| USART1 TX DMA 映射 | GD32F4xx 官方 DMA 映射表中，外设选择 4 的 DMA0 CH6 对应 USART1_TX，DMA0 CH5 对应 USART1_RX | [GD32F4xx 官方用户手册 Rev2.7](https://www.gd32mcu.com/data/documents/userManual/GD32F4xx_User_Manual_Rev2.7_CN.pdf)；原工程 RX 证据见上一行 |
| 当前 RS485 DE | 已有 `RS485_DE_SetTransmit()`、`RS485_DE_SetReceive()`，分别操作 PA1 高/低电平 | `../HardWare/USART/USART.c:88-96`、`../HardWare/USART/USART.h:22-24,32-34` |
| 当前 USART1 DMA/APP_RS485 缺口 | 搜索词 `USART1_DMA|APP_RS485|RS485_Send`，范围 `../HardWare`、`../Function`、`../HeaderFiles`、`../User`，当前 0 命中 | 搜索命令输出：0 命中；当前只有 USART0 DMA 和 USART1 初始化实现。 |

## 四、能力地图核对

| 能力类型 | 是否已有可复用能力 | 复用入口（具体路径） | 本次处理 | 若新增，为何不能复用 |
|----------|--------------------|---------------------|----------|---------------------|
| 前端组件 / 页面模式 | 否 | 不涉及 | 不涉及 | 本轮不修改 HTML 页面。 |
| 共享状态 / hooks / 工具函数 | 是 | `../HardWare/USART/USART.c/.h`、`../Function/APP_UART.c/.h` | 扩展 | 复用 USART0 的 DMA 初始化、忙状态查询、等待完成和 APP 包装结构；USART1 只替换外设、DMA 通道和 DE 时序。 |
| 后端 Service / Mapper | 否 | 不涉及 | 不涉及 | 嵌入式工程无后端服务。 |
| 权限 / 审计 / 异常 / 日志 | 否 | 不涉及 | 不涉及 | 本轮不新增权限或日志。 |
| 数据库脚本 / 测试数据 | 否 | 不涉及 | 不涉及 | 不涉及数据库。 |
| 文档模板 / 流程文档 | 是 | `.ai-governance`、`docs/历史档案/任务归档` | 复用 | 使用现有治理设计和任务归档格式。 |

## 五、设计方案

### 5.1 推荐方案

1. 在 `USART.c/.h` 中增加 USART1 TX DMA 配置：
   - DMA 外设：`DMA0`
   - DMA 通道：`DMA_CH6`
   - 外设选择：`DMA_SUBPERI4`
   - 方向：内存到 USART1 数据寄存器
   - 数据宽度：8 位
   - 内存递增、非循环、高优先级
2. 在 `USART1_Init()` 末尾调用 USART1 TX DMA 初始化函数，使通道处于关闭且标志已清除的空闲状态。
3. 新增硬件层接口，保持 USART0 DMA 的非阻塞风格：
   - `USART1_DMA_Send(const uint8_t *data, uint16_t length)`：启动一次发送；空指针、零长度或 DMA 忙时返回 0。
   - `USART1_DMA_IsBusy(void)`：检查 DMA 错误、DMA 完成和 USART1 `TC`；确认发送完成后关闭 DMA 请求、关闭通道、清标志并将 DE 拉低。
   - `USART1_DMA_Wait(void)`：轮询等待发送完成。
4. 新增 `Function/APP_RS485.c/.h` 用户层包装：
   - `APP_RS485_SendBytes()`：启动非阻塞二进制发送。
   - `APP_RS485_SendString()`：启动非阻塞字符串发送。
   - `APP_RS485_IsSending()`：查询发送状态。
   - `APP_RS485_WaitSendDone()`：等待发送结束并确保回到接收方向。
5. 将 `APP_RS485.c` 登记到 EIDE 和 Keil 工程；在 `HeaderFiles.h` 汇总 `APP_RS485.h`，保持应用接口可被工程统一引用。
6. DMA 发送缓冲区采用调用方提供的内存，不在底层复制数据；调用方必须保证缓冲区在 `APP_RS485_IsSending()` 返回 0 或 `APP_RS485_WaitSendDone()` 返回前保持有效且内容不变。

### 5.2 DE 时序

```text
接收状态（PA1=0）
        |
        | APP_RS485_SendBytes()
        v
PA1=1 -> 配置 DMA -> 启动 USART1 TX DMA
                         |
                         | DMA FTF
                         v
                    等待 USART1 TC
                         |
                         v
              关闭 DMA 请求/通道 -> PA1=0
```

DE 的切换只允许由 USART1 DMA 硬件层完成，APP 层不直接操作 PA1，避免 DMA 尚未发送完最后一位时提前切回接收。

### 5.3 不采用的方案

| 方案 | 核心做法 | 不采用原因 |
|------|----------|------------|
| 直接复制 `081501` 完整 RS485 驱动 | 一次加入 RX DMA、USART1 空闲中断、TIMER6 T3.5、缓存和协议帧 | 超出本轮“DMA + 发送封装”范围，且会引入尚未确认的接收缓存与协议边界。 |
| 复用 USART0 的 DMA1 CH7 | USART1 也使用 DMA1 CH7 和 USART0 相同配置 | 会与现有 USART0 TX DMA 争用同一 DMA 通道；官方映射明确 USART1_TX 应使用 DMA0 CH6、`DMA_SUBPERI4`。 |
| 在 APP 层直接拉高/拉低 PA1 | APP 发送前后手动控制 DE | APP 无法准确知道 DMA 最后一位何时发送完成，存在提前切换方向导致尾字节丢失的风险。 |
| 使用非阻塞接口复制字符串到局部临时数组 | APP_RS485 内部用局部数组后立即启动 DMA | DMA 仍在使用局部数组时函数已返回，会产生悬空缓冲区；本轮直接使用调用方缓冲区并明确生命周期。 |

### 5.4 复用与新增边界

- 本次复用：USART0 TX DMA 的参数结构、标志处理、忙状态查询和等待完成逻辑；现有 USART1 GPIO/USART 初始化和 DE 控制接口。
- 本次扩展：`HardWare/USART` 增加 USART1 TX DMA 专用 DMA0 CH6 配置和 DE 自动时序。
- 本次新增：`APP_RS485.c/.h`，因为 `APP_UART.c/.h` 的接口语义绑定 USART0，不能复用为带 RS485 方向控制的应用接口而不造成总线语义混淆。
- **明确不做：** USART1 RX DMA、空闲中断、DMA 中断、T3.5 定时、接收缓存、环形队列、协议解析、格式化 `printf`、自动重发和调度器任务。

## 六、影响范围

| 范围 | 是否影响 | 具体对象与说明 |
|------|----------|----------------|
| 前端页面 | 否 | 本轮用户只要求加入工程代码，不修改 HTML/Markdown 课件。 |
| 后端接口 | 否 | 不涉及后端。 |
| 数据库 | 否 | 不涉及数据库。 |
| 权限 | 否 | 不涉及权限。 |
| 脚本 / 配置 | 是 | 新增 `APP_RS485.c` 后修改 `.eide/eide.yml` 和 `Epiphany_GD32_CIMC.uvprojx` 的 Function 文件登记；增加 `HeaderFiles.h` 汇总头文件引用。 |
| 项目文档 | 是 | 更新本设计并新增任务归档。 |
| API 文档 | 否 | 本轮不修改 HTML API 讲义；后续课件同步另行确认。 |
| 流程文档 | 否 | 不涉及开发流程。 |

## 七、风险与回滚

| 风险 | 触发条件 | 影响 | 缓解措施 |
|------|----------|------|----------|
| DMA 通道选择错误 | 实际芯片/库版本与映射表不一致 | DMA 不触发，PA2 无发送波形 | 使用 GD32F4xx 官方 DMA 表和当前库中的 DMA0 CH6/`DMA_SUBPERI4` 配置；编译后上板观察 PA2。 |
| DE 提前拉低 | 只判断 DMA FTF，不等待 USART1 `TC` | 最后一个字节尚未完全移出，RS485 尾字节丢失 | `USART1_DMA_IsBusy()` 必须同时确认 DMA FTF 和 USART1 TC 后才恢复接收。 |
| 发送缓冲区被覆盖 | DMA 发送尚未结束，调用方修改或释放数据 | 发送内容被破坏 | API 文档明确缓冲区生命周期；提供 `APP_RS485_WaitSendDone()`。 |
| 忙状态下重复启动 | 上一次 DMA 未完成时再次调用发送 | 数据覆盖或方向时序异常 | 启动函数检测 busy，忙时返回 0；不排队、不隐式覆盖。 |
| 构建入口遗漏新 APP 文件 | 只修改 EIDE 或只修改 Keil | 某一构建入口链接缺少 APP_RS485 实现 | 同步更新 `.eide/eide.yml` 和 `Epiphany_GD32_CIMC.uvprojx`，并静态检查文件登记。 |

- **回滚方案：** 删除 `APP_RS485.c/.h`，移除 `HeaderFiles.h` 的汇总引用和 EIDE/Keil 文件登记，回滚 `USART.c/.h` 中新增的 USART1 TX DMA 接口；保留已经完成的 USART1 基础初始化、PA1 DE 控制和 USART0 DMA。

## 八、验收标准

| 验收项 | 验证命令 / 操作 | 期望结果 | 实际结果 | 状态 |
|--------|----------------|----------|----------|------|
| 功能验收 | 对 `USART.c`、`APP_RS485.c`、`Function.c` 执行 GD32F470 头文件环境语法检查 | 无语法错误；USART1 TX DMA 接口和 APP 包装接口声明/实现一致 | 三个文件语法检查通过 | ✅ |
| DMA 映射验收 | 静态检查 DMA 外设、通道和子外设宏 | USART1 TX 使用 DMA0 CH6、`DMA_SUBPERI4`，USART0 DMA1 CH7 不变 | `USART.c:7-9` 为 DMA0 CH6/`DMA_SUBPERI4`；USART0 配置保持 DMA1 CH7 | ✅ |
| DE 时序验收 | 静态检查发送启动、DMA FTF、USART1 TC、DE 恢复路径 | 启动发送前 PA1=1；确认 FTF+TC 后 PA1=0；错误路径也恢复 PA1=0 | `USART1_DMA_Send()` 拉高 DE；`USART1_DMA_IsBusy()` 同时检查 FTF/TC；完成和错误路径调用 `usart1_dma_tx_finish()` 拉低 DE | ✅ |
| APP 接口验收 | 检查 `APP_RS485.c/.h` 和调用关系 | 提供二进制/字符串启动、忙状态和等待完成接口；不直接访问 GPIO | `APP_RS485.c/.h` 提供 4 个接口，只调用 USART1 DMA API | ✅ |
| 工程登记验收 | 检查 `.eide/eide.yml`、`Epiphany_GD32_CIMC.uvprojx` | `APP_RS485.c` 在 EIDE/Keil 的 Function 组中均登记 | EIDE 与 Keil 均已登记 `APP_RS485.c` | ✅ |
| 文档验收 | 检查本设计、能力地图和任务归档 | 记录 DMA 通道、DE 时序、缓冲区边界和未实现项 | 已更新治理设计、能力地图并新增任务归档 | ✅ |
| 硬件验收 | 烧录后发送数据并用示波器/逻辑分析仪观察 PA1、PA2 | PA1 发送期间为高，最后一位完成后为低；PA2 有完整数据波形 | 待上板验证 | ⬜ |

## 九、实现前结论

- [x] 已完成 G1 复杂度判定。
- [x] 已完成工程现状调查和能力地图核对。
- [x] 已形成 USART1 TX DMA、DE 自动时序和 APP_RS485 包装方案。
- [x] 用户已确认按“TX DMA + 非阻塞 APP_RS485 发送包装，发送完成后自动恢复接收；暂不实现 RX DMA”进入实现。
- [ ] 用户已确认降级为轻量流程。

## 十、实现完成与 G3 结果

- 用户确认原话：“实现吧”。
- 已完成硬件层：
  - `USART.c` 增加 DMA0 CH6、`DMA_SUBPERI4` 的 USART1 TX DMA 初始化。
  - `USART1_DMA_Send()` 启动非阻塞发送，DMA 忙时拒绝新的发送请求。
  - `USART1_DMA_IsBusy()` 同时检查 DMA 错误、DMA FTF 和 USART1 TC；发送完成或错误时关闭 DMA 并将 PA1 DE 拉低。
  - `USART1_DMA_Wait()` 轮询等待发送完成。
- 已完成 APP 层：
  - 新增 `Function/APP_RS485.c/.h`，提供二进制发送、字符串发送、忙状态查询和等待完成接口。
  - APP 层不直接访问 PA1，RS485 方向由 USART 硬件层统一管理。
- 已完成工程登记：
  - `.eide/eide.yml` 增加 `../Function/APP_RS485.c`。
  - `Epiphany_GD32_CIMC.uvprojx` 的 Function 组增加 `APP_RS485.c`。
  - `HeaderFiles/HeaderFiles.h` 汇总 `APP_RS485.h`。
- 语法验证：`USART.c`、`APP_RS485.c`、`Function.c` 均通过 GCC `-fsyntax-only`；USART.c 报告的是 PC GCC 检查 32 位 MCU 地址转换的同类警告（USART0 原有两处、USART1 本次新增两处），未产生错误。
- 未完成项：当前环境未检测到 Keil `armcc/armclang` 或 EIDE 构建命令，尚未进行 Keil/EIDE 完整链接构建；尚未烧录目标板实测 PA1、PA2 波形；RX DMA、空闲中断、协议层和 HTML 课件同步不在本轮范围。

### 10.1 缓冲区使用约束

`APP_RS485_SendBytes()` 和 `APP_RS485_SendString()` 启动的是非阻塞 DMA，调用方必须保证传入缓冲区在 `APP_RS485_IsSending()` 返回 0 或 `APP_RS485_WaitSendDone()` 返回前保持有效且内容不变。

### 10.2 回滚边界

如需回滚，删除 `APP_RS485.c/.h`，移除 `HeaderFiles.h` 汇总引用和 EIDE/Keil 文件登记，撤销 `USART.c/.h` 中本次新增的 USART1 TX DMA 接口；保留 USART1 基础初始化、PA1 DE 控制和 USART0 DMA。

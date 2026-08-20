# 串口0 DMA 发送与发送函数实现前设计

## 文档定位

- 类型：实现前设计
- 来源需求：用户要求“你为我写进串口0的DMA和发送函数”。
- 关联工程：`D:/desktop/2027年CIMC培训/CIMC_GD32_Epiphany/01_Software/V1/APP_V1`
- 复杂度：中
- 状态：已实施
- 最后更新：2026-08-20

## 一、当前理解

本次在现有 USART0 初始化和轮询收发基础上，增加 USART0 的发送 DMA 底层配置，并提供可供 APP 层调用的发送函数。当前按“TX DMA 发送”理解，不同时引入 DMA 接收、空闲中断、协议缓存和 `printf` 重定向。

项目仍遵守既定分层：`HardWare/USART` 只负责 USART0、DMA 和原始发送控制；`Function/APP_UART.c/.h` 负责用户运行函数和对硬件发送接口的调用。

## 二、复杂度判定（G1）

| 硬条件 | 命中 | 依据 |
|--------|------|------|
| H1 涉及文件 ≥5 | 是 | 计划涉及 `HardWare/USART/USART.c`、`USART.h`、`Function/APP_UART.c`、`APP_UART.h`、本设计文档和任务归档，共 6 个任务文件。 |
| H2 改数据库结构 | 否 | 本次不涉及数据库。 |
| H3 新增/改对外接口 | 否 | 新增接口仅供当前嵌入式工程内部调用，不涉及网络 endpoint 或外部协议契约。 |
| H4 涉及权限/鉴权 | 否 | 不涉及权限。 |
| H5 涉及资金/订单/库存 | 否 | 不涉及业务数据。 |
| H6 改公共模块 | 否 | 只扩展当前 USART0 专用硬件模块，不修改被多处复用的公共工具。 |
| H7 引入新依赖 | 否 | 复用工程已有 GD32F4xx 标准外设库，不增加第三方库。 |
| H8 跨端协同 | 否 | 只改嵌入式工程内部文件。 |
| H9 改构建/部署/CI | 否 | `.eide/eide.yml:55` 已登记 `gd32f4xx_dma.c`，本次不新增库源文件或构建依赖。 |
| H10 业务口径不明 | 是 | 用户未指定发送函数采用阻塞还是非阻塞语义，也未指定 DMA 忙时是否拒绝新发送；这些会直接决定接口行为。 |

- 命中条数：2（H1、H10）。
- 判定结果：中等，需完成 G2 设计并经用户确认后实现。
- 用户确认降级：否。

## 三、现状调查结论

| 调查项 | 结论 | 依据 |
|--------|------|------|
| USART0 初始化 | 当前已配置 GPIOA、PA9/PA10、AF7、USART0 时钟和 8N1 格式。 | `../HardWare/USART/USART.c:3-30`。 |
| 当前发送能力 | 当前只有单字节轮询发送和字符串轮询发送，发送函数等待 `USART_FLAG_TBE`。 | `../HardWare/USART/USART.c:33-54`、`../HardWare/USART/USART.h:17-20`。 |
| 当前 DMA 能力 | USART0 硬件文件中尚未出现 DMA 配置或 DMA 发送接口。 | 对 `../HardWare/USART/*` 搜索 `dma_|DMA_|usart_dma_transmit_config`，当前实现文件 0 命中。 |
| APP 串口层 | `APP_UART.c` 和 `APP_UART.h` 当前为空，可以承载用户层发送函数。 | `../Function/APP_UART.c`、`../Function/APP_UART.h` 文件长度均为 0。 |
| 原始 USART0 DMA 证据 | `081501` 原始 USART0 已使用 DMA1 通道5、子外设4处理接收，可作为本工程 USART0 DMA 资源选择的参考。 | `D:/desktop/2027年CIMC培训/081501/APP/Driver/USART/USART.c:20-37`。 |
| DMA 标准库 | DMA 单数据结构体、单次模式初始化、通道使能和完成标志接口均已存在。 | `../Library/GD32F4xx_standard_peripheral/Include/gd32f4xx_dma.h:212-226,358-428`。 |
| 工程登记 | DMA 标准外设库源文件已参与 EIDE 构建，不需要新增第三方依赖。 | `.eide/eide.yml:55`；当前构建产物中已有 `gd32f4xx_dma.o`。 |

## 四、能力地图核对（G2）

| 能力类型 | 是否已有可复用能力 | 复用入口 | 本次处理 | 若新增，为何不能复用 |
|----------|---------------------|----------|----------|---------------------|
| 硬件模块分层 | 是 | `../HardWare/LED`、`../HardWare/KEY`、`../HardWare/USART` | 复用 | 不适用。 |
| USART0 轮询发送 | 是 | `../HardWare/USART/USART.c:33-54` | 保留，作为短报文和调试备用接口 | 不适用。 |
| GD32 DMA 标准外设 API | 是 | `../Library/GD32F4xx_standard_peripheral/Include/gd32f4xx_dma.h`、`gd32f4xx_usart.h` | 复用 `dma_single_data_parameter_struct`、`dma_single_data_mode_init()` 和 `usart_dma_transmit_config()` | 不适用。 |
| USART0 TX DMA 封装 | 否 | 当前 `HardWare/USART` 搜索 DMA 发送接口为 0 命中 | 新增硬件层 DMA 初始化、启动、完成检查和清理 | 当前工程没有 USART0 TX DMA 封装；直接复制 `081501` 会把 DMA 接收、空闲中断和帧缓存一并带入，超出本次范围。 |
| APP 串口发送函数 | 否 | `../Function/APP_UART.c/.h` 为空 | 新增 APP 层发送包装函数 | 当前没有 APP 层串口运行函数可复用。 |
| 构建配置 | 是 | `.eide/eide.yml:55` 已包含 DMA 库源文件 | 不扩展 | 不适用。 |

## 五、设计方案

### 5.1 推荐方案

#### 硬件层

在 `HardWare/USART/USART.c/.h` 中增加 USART0 TX DMA：

1. USART0 初始化时开启 `RCU_DMA1`，配置 USART0 TX 对应的 DMA1 通道7、`DMA_SUBPERI4`。
2. 使用 `dma_single_data_parameter_struct` 配置：
   - `direction = DMA_MEMORY_TO_PERIPH`：内存到 USART 数据寄存器。
   - `memory0_addr`：待发送数据首地址，由每次发送动态配置。
   - `memory_inc = DMA_MEMORY_INCREASE_ENABLE`：发送下一个字节时递增内存地址。
   - `periph_addr = (uint32_t)&USART_DATA(USART0)`：固定 USART0 数据寄存器地址。
   - `periph_inc = DMA_PERIPH_INCREASE_DISABLE`：外设地址不递增。
   - `periph_memory_width = DMA_PERIPH_WIDTH_8BIT`：按字节发送。
   - `circular_mode = DMA_CIRCULAR_MODE_DISABLE`：一帧发送一次。
   - `priority = DMA_PRIORITY_HIGH`：使用高优先级。
3. 只在启动发送时打开 `usart_dma_transmit_config(USART0, USART_TRANSMIT_DMA_ENABLE)`；DMA 完成后关闭 DMA 请求和通道，清理完成标志。
4. 提供以下底层接口：
   - `uint8_t USART0_DMA_Send(const uint8_t *data, uint16_t length)`：启动一帧 DMA 发送，忙时返回失败。
   - `uint8_t USART0_DMA_IsBusy(void)`：查询 DMA 是否仍在发送。
   - `void USART0_DMA_Wait(void)`：等待 DMA 完成并等待 USART 最后一个停止位发送完毕。
5. 保留现有 `USART0_SendByte()` 和 `USART0_SendString()`，避免破坏现有轮询调用。

#### APP 层

在 `Function/APP_UART.c/.h` 中增加用户运行函数：

- `uint8_t APP_UART_SendString(const char *string)`：计算字符串长度后调用 `USART0_DMA_Send()`。
- APP 层不直接访问 `DMA1`、`DMA_CH7`、`USART_DATA()` 等硬件细节。
- APP 层只根据返回值判断“已启动”或“当前忙”，不在发送函数中加入协议解析和业务状态机。

### 5.2 不采用的方案

| 方案 | 核心做法 | 不采用原因 |
|------|----------|------------|
| 直接复制 `081501/APP/Driver/USART/USART.c` | 同时加入 USART0 DMA 接收、空闲中断、帧缓存和发送逻辑 | 会超出本次 TX DMA 范围，并引入中断与缓存边界。 |
| 只写一个阻塞式 DMA 字符串函数 | 启动 DMA 后在函数内部一直等待完成 | CPU 仍会被整帧占用，不利于体现 DMA 的非阻塞价值；同时无法表达 DMA 忙状态。 |
| 在 `APP_UART.c` 中直接配置 DMA 寄存器 | APP 层直接调用 DMA 初始化函数和寄存器宏 | 违反项目的硬件层 / APP 层分层约定。 |
| 立即加入 DMA 完成中断 | 配置 DMA FTF 中断和 IRQ Handler | 本次只先实现 DMA 发送与查询，避免把中断并发、回调和调度器改动同时引入。 |

### 5.3 复用与新增边界

- 本次复用：USART0 的 PA9/PA10/AF7 初始化、现有轮询发送接口、GD32F4xx DMA 标准库和 USART DMA API。
- 本次扩展：`HardWare/USART/USART.c/.h` 增加 TX DMA 原语，`Function/APP_UART.c/.h` 增加用户层发送包装。
- 本次新增：USART0 TX DMA 通道配置和 APP 层发送函数。
- **明确不做：** 不实现 DMA RX；不实现 USART0 空闲中断；不实现 DMA 中断；不实现环形队列、双缓冲、协议解析、printf 重定向和 USART1/RS485。

## 六、影响范围

| 范围 | 是否影响 | 具体对象与说明 |
|------|----------|----------------|
| 前端页面 | 否 | 本次用户只要求工程代码，暂不同步 UART HTML/Markdown 课件。 |
| 后端接口 | 否 | 不涉及。 |
| 数据库 | 否 | 不涉及。 |
| 权限 | 否 | 不涉及。 |
| 脚本 / 配置 | 否 | DMA 库源文件已在 `.eide/eide.yml:55` 登记，本次不改构建配置。 |
| 项目文档 | 是 | 增加本实现前设计和完成后的任务归档。 |
| API 文档 | 否 | 当前接口为工程内部 C 函数，不另建外部 API 文档。 |
| 流程文档 | 否 | 不涉及流程变更。 |

## 七、风险与回滚

| 风险 | 触发条件 | 影响 | 缓解措施 |
|------|----------|------|----------|
| DMA 资源映射错误 | DMA1 通道7或子外设选择与当前芯片型号不匹配 | DMA 不产生发送请求，串口无输出 | 以 GD32F4xx 用户手册和当前 `081501` 工程资源选择交叉核对；实现后做静态检查和目标板串口实测。 |
| DMA 发送期间重复调用 | 上一帧尚未完成时再次启动发送 | 新数据覆盖 DMA 配置或发送失败 | `USART0_DMA_Send()` 忙时直接返回 0，APP 层不覆盖底层状态。 |
| 数据缓冲区生命周期错误 | 发送启动后调用方立即修改或释放 `data` | 串口输出内容被破坏 | 推荐第一次实现采用“调用方保持缓冲区有效直到发送完成”的规则，并在头文件注释中明确；后续需要时再增加复制队列。 |
| DMA 完成但最后一位尚未发完 | 只看 DMA FTF 就切换通信方向或复用外设 | 最后一个字节可能仍在移位寄存器中 | `USART0_DMA_Wait()` 先等待 DMA FTF，再等待 `USART_FLAG_TC`。 |

- 回滚方案：删除新增 `APP_UART.c/.h` 中的发送包装和 `HardWare/USART` 中的 DMA 接口/配置，恢复保留的轮询发送；本次不修改 LED、KEY、SysTick 和现有 USART0 初始化格式。

## 八、验收标准（G3 计划）

| 验收项 | 验证命令 / 操作 | 期望结果 | 实际结果 | 状态 |
|--------|----------------|----------|----------|------|
| DMA 配置静态检查 | 搜索 `DMA1`、`DMA_CH7`、`DMA_SUBPERI4`、`DMA_MEMORY_TO_PERIPH` | TX DMA 配置完整，外设地址固定为 USART0 数据寄存器 | 待实现 | ⬜ |
| 接口边界 | 检查 `USART.h` 和 `APP_UART.h` | 硬件细节只出现在 USART 模块，APP 只调用包装接口 | 待实现 | ⬜ |
| 忙状态处理 | 静态检查 `USART0_DMA_Send()` 的空指针、零长度和 busy 分支 | 非法参数或上一帧未完成时返回 0，不改写 DMA | 待实现 | ⬜ |
| 完成清理 | 检查 `USART0_DMA_Wait()` | DMA FTF 和 USART TC 均完成后关闭 DMA 请求并清标志 | 待实现 | ⬜ |
| 工程构建 | 执行 EIDE AC5 完整重构建 | 0 Error、0 Warning | 待实现 | ⬜ |
| 目标板发送 | APP 层启动一段已知字符串，串口工具连接 PA9/PA10 | 上位机收到完整字符串，连续发送时 busy 行为符合接口定义 | 待硬件验证 | ⬜ |

## 九、实现前结论

- [x] 已完成 G1 复杂度判定。
- [x] 已完成现状调查和能力地图核对。
- [x] 已形成 USART0 TX DMA + APP 发送包装的分层方案。
- [x] 用户已确认进入实现：“你开始做吧”。
- [x] 已完成代码实现和 G3 验收。

## 十、待用户确认（阻塞点）

- 推荐方案：USART0 使用 DMA1 CH7 / `DMA_SUBPERI4` 做 TX，采用非阻塞启动 + busy 查询 + 可选等待完成的接口。
- 复用：现有 USART0 初始化、轮询发送、GD32F4xx DMA 标准库和 USART DMA API。
- 新增：`HardWare/USART` 的 TX DMA 底层接口，以及 `Function/APP_UART` 的用户层字符串发送包装；新增理由是当前两层均没有 USART0 TX DMA 能力。
- 明确不做：DMA 接收、空闲中断、DMA 中断、环形队列、协议解析、printf 重定向、USART1/RS485。
- 主要风险：DMA 通道映射、发送期间重复调用、调用方缓冲区生命周期和 DMA FTF 与 USART TC 的区别。
- 待确认口径：本次是否按“TX DMA 发送、非阻塞启动、DMA 忙时返回失败、调用方保持发送缓冲区有效”实现。

## 十、实现与 G3 验收结果

- `../HardWare/USART/USART.c:3-53` 已增加 USART0 TX DMA1 CH7 / `DMA_SUBPERI4` 的单数据模式初始化。
- `../HardWare/USART/USART.c:127-199` 已增加 `USART0_DMA_Send()`、`USART0_DMA_IsBusy()` 和 `USART0_DMA_Wait()`。
- `USART0_DMA_Send()` 使用内存到外设、8 位宽度、内存地址递增、外设地址固定、单次传输；DMA 发送请求只在发送期间打开。
- `USART0_DMA_IsBusy()` 同时检查 DMA 完成标志和 USART `TC` 标志；完成后关闭 DMA 请求、关闭通道并清理 DMA 标志。
- `../Function/APP_UART.c:3-28`、`APP_UART.h:1-11` 已增加用户层字符串发送、忙状态查询和发送完成等待函数；APP 层不访问 DMA 寄存器。
- `.eide/eide.yml:31` 和 `Epiphany_GD32_CIMC.uvprojx:445-449` 已登记 `APP_UART.c`。

| 验收项 | 验证方式 | 实际结果 | 状态 |
|--------|----------|----------|------|
| DMA 配置 | `rg` 检查 DMA1、CH7、SUBPERI4、内存到外设和 USART 数据寄存器地址 | 均命中 `USART.c:3-53`，配置完整 | ✅ |
| 接口边界 | 检查 `USART.h`、`APP_UART.h`、`APP_UART.c` | 硬件 DMA 细节位于 USART 层，APP 层只调用封装接口 | ✅ |
| 参数和 busy 处理 | 静态检查 `USART0_DMA_Send()` | 空指针、零长度和发送中状态返回 0；合法请求返回 1 | ✅ |
| 完成清理 | 静态检查 `USART0_DMA_IsBusy()` / `USART0_DMA_Wait()` | 同时等待 DMA FTF 与 USART TC，并清理通道/请求/标志 | ✅ |
| 工程构建 | `unify_builder.exe -p build/Epiphany_GD32_CIMC/builder.params --rebuild --no-color` | exit 0；40 个 C 文件、1 个汇编文件；0 错误、0 警告；`Code=4496 RO-data=460 RW-data=56 ZI-data=1160` | ✅ |
| 目标板串口发送 | 烧录后连接 PA9/PA10 串口工具发送已知字符串 | 尚未进行实物板卡验证 | ⬜ |

## 十一、后续边界

- 本次仅实现 USART0 TX DMA；DMA RX、USART 空闲中断、DMA 完成中断、环形缓存和协议层仍未实现。
- 发送数据缓冲区必须在 DMA 完成前保持有效；当前实现没有复制队列。
- 目标板实测仍需连接 PA9 TX、PA10 RX，并验证连续调用时 `APP_UART_IsSending()` 的 busy 行为。
